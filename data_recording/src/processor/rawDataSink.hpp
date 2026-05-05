#pragma once

#include <thread>

#include "globalLoggerQuill.hpp"
#include "utils.hpp"
#include "sink.hpp"
#include "dataRecordingStructs2.hpp"
#include "mpmc_queue.hpp"
#include "globals.hpp"

#define NUM_UPDATES 10'00'000

struct UpdateStruct
{
    uint64_t m_quoteUpdates = 0;
    uint64_t m_tradeUpdates = 0;
    uint64_t m_snapshotUpdates = 0;
    uint64_t m_refreshUpdates = 0;
    uint64_t m_openInterestUpdates = 0;

    std::string toString() const
    {
        return "Quote: " + std::to_string(m_quoteUpdates) + ", Trade: " + std::to_string(m_tradeUpdates) + ", Snapshot: " + std::to_string(m_snapshotUpdates) + ", Refresh: " + std::to_string(m_refreshUpdates) + ", OpenInterest: " + std::to_string(m_openInterestUpdates);
    }
};

class RawDataSink : public Sink
{
private:
    std::unordered_map<std::string, std::string> m_symbolToOutputFileMap;
    std::thread m_writerThread;
    ThreadQueue<ShmStruct> m_threadQueue;
    int m_fileWriterCore;
    std::unordered_map<std::string, UpdateStruct> m_underlyingSymbolToUpdateMap;
    uint64_t m_numUpdates = 0;

    template <typename T>
    void writeToFile(std::ofstream &outFile, const T &packet)
    {
        outFile.write(reinterpret_cast<const char *>(&packet), sizeof(T));
    }

    void writeQuoteFields(std::ofstream &outFile, const Quote *quotePtr, const ActionTypeAndQuoteMask actionAndQuoteMask)
    {
        if (quotePtr == nullptr)
        {
            ERROR("RawDataSink - File Writer - Write Quote Fields - Received NULL quote pointer");
            ERROR("SlackAlert - RawDataSink - File Writer - Write Quote Fields - Received NULL quote pointer");
            return;
        }

        if (actionAndQuoteMask.hasBidPrice())
        {
            writeToFile(outFile, quotePtr->m_bidPrice);
            writeToFile(outFile, quotePtr->m_bidPartCode);
        }

        if (actionAndQuoteMask.hasBidSize())
        {
            writeToFile(outFile, quotePtr->m_bidSize);
        }

        if (actionAndQuoteMask.hasAskPrice())
        {
            writeToFile(outFile, quotePtr->m_askPrice);
            writeToFile(outFile, quotePtr->m_askPartCode);
        }

        if (actionAndQuoteMask.hasAskSize())
        {
            writeToFile(outFile, quotePtr->m_askSize);
        }

        writeToFile(outFile, quotePtr->m_quoteCond3AndCond4);
    }

    void printUpdateInfo()
    {
        INFO("RawDataSink - Received {} Updates, Num Symbols: {}", NUM_UPDATES, m_underlyingSymbolToUpdateMap.size());

        for (const auto &[underlyingSymbol, updateInfo] : m_underlyingSymbolToUpdateMap)
        {
            INFO("RawDataSink - Underlying Symbol: {}, Updates: {}", underlyingSymbol, updateInfo.toString());
        }

        m_underlyingSymbolToUpdateMap.clear();
    }

    void dumpData(const ShmStruct *msg)
    {
        if (msg == nullptr)
        {
            ERROR("RawDataSink - File Writer - Dump Data - Received NULL pointer");
            return;
        }

        const TickerInfo tickerInfo = processIceTicker(msg->m_symbol);
        const std::string filepath = getFilePath(msg->m_symbol, tickerInfo);

        ++m_numUpdates;

        if (m_numUpdates == NUM_UPDATES)
        {
            m_numUpdates = 0;
            printUpdateInfo();
        }

        std::ofstream outFile(filepath, std::ios::binary | std::ios::app);
        if (!outFile.is_open())
        {
            ERROR("RawDataSink - File Writer - Dump Data - Failed to open binary file for symbol {}, Path: {}", msg->m_symbol, filepath);
            return;
        }

        const auto actionTypeAndQuoteMask = msg->m_messageHeader.m_actionTypeAndQuoteMask;
        int packetSize = 0;

        switch (actionTypeAndQuoteMask.getActionType())
        {
        case ACTION_TYPE::Snapshot:
            ++m_underlyingSymbolToUpdateMap[tickerInfo.m_underlying].m_snapshotUpdates;
            packetSize = sizeof(Snapshot);
            break;

        case ACTION_TYPE::Trade:
            ++m_underlyingSymbolToUpdateMap[tickerInfo.m_underlying].m_tradeUpdates;
            packetSize = sizeof(Trade);
            break;

        case ACTION_TYPE::Refresh:
            ++m_underlyingSymbolToUpdateMap[tickerInfo.m_underlying].m_refreshUpdates;
            packetSize = sizeof(Refresh);
            break;

        case ACTION_TYPE::OpenInterest:
            ++m_underlyingSymbolToUpdateMap[tickerInfo.m_underlying].m_openInterestUpdates;
            packetSize = sizeof(OpenInterest);
            break;

        case ACTION_TYPE::Quote:
        {
            ++m_underlyingSymbolToUpdateMap[tickerInfo.m_underlying].m_quoteUpdates;
            writeToFile(outFile, msg->m_messageHeader);

            const Quote *quotePtr = reinterpret_cast<const Quote *>(msg->m_data);
            writeQuoteFields(outFile, quotePtr, actionTypeAndQuoteMask);
            return;
        }

        default:
            ERROR("RawDataSink - File Writer - Dump Data - Invalid Action Type Received From Queue - Action Type: {}", static_cast<int>(actionTypeAndQuoteMask.getActionType()));
            return;
        }

        writeToFile(outFile, msg->m_messageHeader);
        outFile.write(reinterpret_cast<const char *>(msg->m_data), packetSize);
    }

    std::string getFilePath(const std::string &symbol, const TickerInfo &tickerInfo) // add timestamp based logic
    {
        auto it = m_symbolToOutputFileMap.find(symbol);
        if (it != m_symbolToOutputFileMap.end())
        {
            return it->second;
        }

        const std::filesystem::path underlyingDir = std::filesystem::path(m_outputDir) / tickerInfo.m_underlying;
        createDir(underlyingDir);

        const std::string fullPath = (underlyingDir / (tickerInfo.m_safeName + ".bin")).string();
        m_symbolToOutputFileMap[symbol] = fullPath;
        return fullPath;
    }

    void fileWriter()
    {
        pinToCore(m_fileWriterCore);
        INFO("RawDataSink - File Writer - Thread Started - Output Dir: {}, Core: {}", m_outputDir, m_fileWriterCore);

        while (true)
        {
            while (m_threadQueue.ready())
            {
                dumpData(m_threadQueue.read());
            }

            std::this_thread::yield();

            if (g_exitProgram.load(std::memory_order_acquire))
            {
                break;
            }
        }
    }

public:
    RawDataSink(const pt::ptree &jsonObj) : Sink(jsonObj), m_threadQueue(jsonObj.get<uint64_t>("data_recording.queue_size"))
    {
        m_fileWriterCore = jsonObj.get<int>("data_recording.file_writer_thread_core");
        m_writerThread = std::thread(&RawDataSink::fileWriter, this);
    }

    ~RawDataSink()
    {
        if (m_writerThread.joinable())
        {
            m_writerThread.join();
        }
    }

    template <typename T>
    void onUpdate(const std::string &symbol, const MessageHeader &messageHeader, const T &packet)
    {
        m_threadQueue.push(ShmStruct::create(symbol, messageHeader, packet));
    }
};