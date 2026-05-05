#pragma once

#include <thread>

#include "source.hpp"
#include "globalLoggerQuill.hpp"

#define NON_ISOLATED_CORE 0

struct FileInfo
{
    std::string m_date;
    std::string m_underlyingSymbol;
    std::string m_symbol;
    std::string m_filepath;

    FileInfo(const std::string &date, const std::string &underlyingSymbol, const std::string &symbol, const std::string &filepath)
        : m_date(date), m_underlyingSymbol(underlyingSymbol), m_symbol(symbol), m_filepath(filepath)
    {
        toString();
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "FileInfo {";
        oss << "Date: " << m_date << ", ";
        oss << "Underlying Symbol: " << m_underlyingSymbol << ", ";
        oss << "Symbol: " << m_symbol << ", ";
        oss << "Path: " << m_filepath;
        oss << "}";
        return oss.str();
    }
};

template <typename HandlerT>
class FileParserSource : private Source<HandlerT>
{
private:
    std::vector<int> m_cores;
    int m_numWorkers = 1;
    std::vector<FileInfo> m_files;
    std::string m_inputDir;

    void getAllFiles()
    {
        INFO("get all files: {}", m_inputDir);
        for (const auto &dateDir : std::filesystem::directory_iterator(m_inputDir))
        {
            if (!dateDir.is_directory())
            {
                continue;
            }

            const std::string date = dateDir.path().filename().string();

            for (const auto &underlyingSymbolDir : std::filesystem::directory_iterator(dateDir.path()))
            {
                if (!underlyingSymbolDir.is_directory())
                {
                    continue;
                }
                const std::string underlyingSymbol = underlyingSymbolDir.path().filename().string();

                for (const auto &filepath : std::filesystem::directory_iterator(underlyingSymbolDir.path()))
                {
                    if (filepath.is_directory() || filepath.path().extension().string() != ".zst")
                    {
                        continue;
                    }
                    const std::string symbol = filepath.path().stem().stem().string();

                    m_files.emplace_back(FileInfo(date, underlyingSymbol, symbol, filepath.path().string()));
                    INFO("{}", m_files[m_files.size() - 1].toString());
                }
            }
        }
    }

    void processFile(const FileInfo &fileInfo, const int workerId, const int coreId)
    {
        INFO("File Parser - Processing - {}, WorkerId: {}, Core: {}", fileInfo.toString(), workerId, coreId);

        this->m_handlerPtr->processFile(fileInfo);
    }

    void runWorker(const int workerId)
    {
        const int coreId = m_cores[workerId];

        if (coreId != NON_ISOLATED_CORE && !pinToCore(coreId))
        {
            ERROR("File Parser - Core Pin Failed - Exiting!");
            return;
        }

        for (int job = workerId; job < m_files.size(); job += m_numWorkers)
        {
            processFile(m_files[job], workerId, coreId);
            INFO("File Parser - Process Completed - {}", m_files[job].toString());
        }
    }

public:
    FileParserSource(const pt::ptree &jsonObj, HandlerT *handlerPtr) : Source<HandlerT>(jsonObj, handlerPtr)
    {
        m_inputDir = jsonObj.get<std::string>("file_parser.input_dir");
        this->m_outputDir = jsonObj.get<std::string>("file_parser.output_dir");
        m_numWorkers = jsonObj.get<int>("file_parser.num_cores");

        const auto coresList = jsonObj.get_child_optional("file_parser.cores_list");
        if (coresList && !coresList->empty())
        {
            for (const auto &item : *coresList)
            {
                m_cores.emplace_back(item.second.get_value<int>());
            }

            m_numWorkers = m_cores.size();
        }
        else
        {
            m_cores.assign(m_numWorkers, NON_ISOLATED_CORE);
        }

        getAllFiles();
    }

    void run()
    {
        std::vector<std::thread> workers;
        workers.reserve(m_numWorkers);

        for (int workerId = 0; workerId < m_numWorkers; ++workerId)
        {
            workers.emplace_back(&FileParserSource::runWorker, this, workerId);
        }

        for (auto &worker : workers)
        {
            if (worker.joinable())
            {
                worker.join();
            }
        }

        INFO("File Parser - All Jobs Completed - Happy Trading!");
    }
};