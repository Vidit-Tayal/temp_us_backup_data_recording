#include <type_traits>

#include "zstdParser.hpp"
#include "includes.hpp"
#include "dataRecordingStructs2.hpp"

using QuoteT = Quote_Before_21042026;
using SnapshotT = Snapshot_Before_21042026;

class Stats
{
private:
    uint64_t m_numUpdates = 0;
    uint64_t m_numSnapshotUpdates = 0;
    uint64_t m_numQuoteUpdates = 0;
    uint64_t m_numTradeUpdates = 0;
    uint64_t m_numRefreshUpdates = 0;

    TimestampType m_startTimestamp = 0;
    TimestampType m_endTimestamp = 0;

    TimestampType m_startSnapshotTimestamp = 0;
    TimestampType m_endSnapshotTimestamp = 0;

    TimestampType m_startQuoteTimestamp = 0;
    TimestampType m_endQuoteTimestamp = 0;

    TimestampType m_startTradeTimestamp = 0;
    TimestampType m_endTradeTimestamp = 0;

    TimestampType m_startRefreshTimestamp = 0;
    TimestampType m_endRefreshTimestamp = 0;

    bool m_hasSeenLocalRecvTs = false;
    TimestampType m_prevLocalRecvTimestamp = 0;
    bool m_localRecvTimestampMonotonic = true;
    uint64_t m_numLocalRecvTimestampViolations = 0;

    bool m_hasSeenQuoteExchangeTs = false;
    TimestampType m_prevQuoteExchangeTimestamp = 0;
    bool m_quoteExchangeTimestampMonotonic = true;
    uint64_t m_numQuoteExchangeTimestampViolations = 0;

    bool m_hasSeenTradeExchangeTs = false;
    TimestampType m_prevTradeExchangeTimestamp = 0;
    bool m_tradeExchangeTimestampMonotonic = true;
    uint64_t m_numTradeExchangeTimestampViolations = 0;

    bool m_hasSeenTTV = false;
    QtyType m_prevTTV = 0;
    bool m_ttvMonotonic = true;
    uint64_t m_numTTVViolations = 0;

    uint64_t m_numCrossedBooks = 0;
    bool m_hasSeenCrossedBook = false;
    TimestampType m_firstCrossedBookTimestamp = 0;
    PriceType m_firstCrossedBookBidPrice = 0.0;
    PriceType m_firstCrossedBookAskPrice = 0.0;
    TimestampType m_lastCrossedBookTimestamp = 0;
    PriceType m_lastCrossedBookBidPrice = 0.0;
    PriceType m_lastCrossedBookAskPrice = 0.0;

private:
    void registerOverallTimestamp(const TimestampType ts)
    {
        m_startTimestamp = (m_startTimestamp == 0) ? ts : m_startTimestamp;
        m_endTimestamp = ts;
    }

    void checkLocalRecvTimestamp(const TimestampType ts)
    {
        if (m_hasSeenLocalRecvTs && ts < m_prevLocalRecvTimestamp)
        {
            m_localRecvTimestampMonotonic = false;
            ++m_numLocalRecvTimestampViolations;
        }

        m_prevLocalRecvTimestamp = ts;
        m_hasSeenLocalRecvTs = true;
    }

    void checkQuoteExchangeTimestamp(const TimestampType ts)
    {
        if (m_hasSeenQuoteExchangeTs && ts < m_prevQuoteExchangeTimestamp)
        {
            m_quoteExchangeTimestampMonotonic = false;
            ++m_numQuoteExchangeTimestampViolations;
        }

        m_prevQuoteExchangeTimestamp = ts;
        m_hasSeenQuoteExchangeTs = true;
    }

    void checkTradeExchangeTimestamp(const TimestampType ts)
    {
        if (m_hasSeenTradeExchangeTs && ts < m_prevTradeExchangeTimestamp)
        {
            m_tradeExchangeTimestampMonotonic = false;
            ++m_numTradeExchangeTimestampViolations;
        }

        m_prevTradeExchangeTimestamp = ts;
        m_hasSeenTradeExchangeTs = true;
    }

    void checkTTV(const QtyType ttv)
    {
        if (m_hasSeenTTV && ttv < m_prevTTV)
        {
            m_ttvMonotonic = false;
            ++m_numTTVViolations;
        }

        m_prevTTV = ttv;
        m_hasSeenTTV = true;
    }

    void registerCrossedBook(const TimestampType ts, const PriceType bidPrice, const PriceType askPrice)
    {
        // ignore empty/uninitialized books
        if (bidPrice <= 0.0 || askPrice <= 0.0)
        {
            return;
        }

        if (bidPrice > askPrice)
        {
            ++m_numCrossedBooks;

            if (!m_hasSeenCrossedBook)
            {
                m_firstCrossedBookTimestamp = ts;
                m_firstCrossedBookBidPrice = bidPrice;
                m_firstCrossedBookAskPrice = askPrice;
                m_hasSeenCrossedBook = true;
            }

            m_lastCrossedBookTimestamp = ts;
            m_lastCrossedBookBidPrice = bidPrice;
            m_lastCrossedBookAskPrice = askPrice;
        }
    }

public:
    template <typename T>
    void registerUpdate(const MessageHeader &header, const T &packet)
    {
        ++m_numUpdates;

        registerOverallTimestamp(header.m_localRecvTimestampNs);
        checkLocalRecvTimestamp(header.m_localRecvTimestampNs);

        if constexpr (std::is_same_v<T, SnapshotT>)
        {
            ++m_numSnapshotUpdates;
            m_startSnapshotTimestamp = (m_startSnapshotTimestamp == 0) ? header.m_localRecvTimestampNs : m_startSnapshotTimestamp;
            m_endSnapshotTimestamp = header.m_localRecvTimestampNs;

            registerCrossedBook(header.m_exchangeTimestampNs, packet.m_bidPrice, packet.m_askPrice);
            checkTTV(packet.m_tradeVol);
        }
        else if constexpr (std::is_same_v<T, QuoteT>)
        {
            ++m_numQuoteUpdates;
            m_startQuoteTimestamp = (m_startQuoteTimestamp == 0) ? header.m_localRecvTimestampNs : m_startQuoteTimestamp;
            m_endQuoteTimestamp = header.m_localRecvTimestampNs;

            checkQuoteExchangeTimestamp(header.m_exchangeTimestampNs);
            registerCrossedBook(header.m_exchangeTimestampNs, packet.m_bidPrice, packet.m_askPrice);
        }
        else if constexpr (std::is_same_v<T, Trade>)
        {
            ++m_numTradeUpdates;
            m_startTradeTimestamp = (m_startTradeTimestamp == 0) ? header.m_localRecvTimestampNs : m_startTradeTimestamp;
            m_endTradeTimestamp = header.m_localRecvTimestampNs;

            checkTradeExchangeTimestamp(header.m_exchangeTimestampNs);
            checkTTV(packet.m_tradeVol);
        }
        else if constexpr (std::is_same_v<T, Refresh>)
        {
            ++m_numRefreshUpdates;
            m_startRefreshTimestamp = (m_startRefreshTimestamp == 0) ? header.m_localRecvTimestampNs : m_startRefreshTimestamp;
            m_endRefreshTimestamp = header.m_localRecvTimestampNs;

            registerCrossedBook(header.m_exchangeTimestampNs, packet.m_bidPrice, packet.m_askPrice);
            checkTTV(packet.m_tradeVol);
        }
    }

    bool checksSuccessful() const
    {
        return m_localRecvTimestampMonotonic &&
               m_quoteExchangeTimestampMonotonic &&
               m_tradeExchangeTimestampMonotonic &&
               m_ttvMonotonic;
    }

    std::string toString() const
    {
        auto fmtTs = [](TimestampType ts) -> std::string
        {
            std::ostringstream tsOss;
            tsOss << ts;

            if (ts != 0)
            {
                tsOss << " (" << humanReadable<TIMESTAMP_TYPE::EDT>(ts) << ")";
            }
            else
            {
                tsOss << " (0)";
            }

            return tsOss.str();
        };

        std::ostringstream oss;

        oss << "{";
        oss << "num_updates=" << m_numUpdates
            << ", num_snapshot_updates=" << m_numSnapshotUpdates
            << ", num_quote_updates=" << m_numQuoteUpdates
            << ", num_trade_updates=" << m_numTradeUpdates
            << ", num_refresh_updates=" << m_numRefreshUpdates;

        oss << ", overall_start_local_recv_ts=" << fmtTs(m_startTimestamp)
            << ", overall_end_local_recv_ts=" << fmtTs(m_endTimestamp);

        oss << ", snapshot_start_local_recv_ts=" << fmtTs(m_startSnapshotTimestamp)
            << ", snapshot_end_local_recv_ts=" << fmtTs(m_endSnapshotTimestamp);

        oss << ", quote_start_local_recv_ts=" << fmtTs(m_startQuoteTimestamp)
            << ", quote_end_local_recv_ts=" << fmtTs(m_endQuoteTimestamp);

        oss << ", trade_start_local_recv_ts=" << fmtTs(m_startTradeTimestamp)
            << ", trade_end_local_recv_ts=" << fmtTs(m_endTradeTimestamp);

        oss << ", refresh_start_local_recv_ts=" << fmtTs(m_startRefreshTimestamp)
            << ", refresh_end_local_recv_ts=" << fmtTs(m_endRefreshTimestamp);

        oss << ", local_recv_timestamp_monotonic=" << (m_localRecvTimestampMonotonic ? "true" : "false")
            << ", local_recv_timestamp_violations=" << m_numLocalRecvTimestampViolations;

        oss << ", quote_exchange_timestamp_monotonic=" << (m_quoteExchangeTimestampMonotonic ? "true" : "false")
            << ", quote_exchange_timestamp_violations=" << m_numQuoteExchangeTimestampViolations;

        oss << ", trade_exchange_timestamp_monotonic=" << (m_tradeExchangeTimestampMonotonic ? "true" : "false")
            << ", trade_exchange_timestamp_violations=" << m_numTradeExchangeTimestampViolations;

        oss << ", ttv_monotonic=" << (m_ttvMonotonic ? "true" : "false")
            << ", ttv_violations=" << m_numTTVViolations;

        oss << ", num_crossed_books=" << m_numCrossedBooks;

        if (m_hasSeenCrossedBook)
        {
            oss << ", first_crossed_book_timestamp=" << fmtTs(m_firstCrossedBookTimestamp)
                << ", first_crossed_book_bid_price=" << m_firstCrossedBookBidPrice
                << ", first_crossed_book_ask_price=" << m_firstCrossedBookAskPrice
                << ", last_crossed_book_timestamp=" << fmtTs(m_lastCrossedBookTimestamp)
                << ", last_crossed_book_bid_price=" << m_lastCrossedBookBidPrice
                << ", last_crossed_book_ask_price=" << m_lastCrossedBookAskPrice;
        }
        else
        {
            oss << ", first_crossed_book_timestamp=" << fmtTs(0)
                << ", first_crossed_book_bid_price=0"
                << ", first_crossed_book_ask_price=0"
                << ", last_crossed_book_timestamp=" << fmtTs(0)
                << ", last_crossed_book_bid_price=0"
                << ", last_crossed_book_ask_price=0";
        }

        oss << ", checks_successful=" << (checksSuccessful() ? "true" : "false");
        oss << "}";

        return oss.str();
    }
};

template <typename T, typename = void>
struct has_toString : std::false_type
{
};

template <typename T>
struct has_toString<T, std::void_t<decltype(std::declval<T>().toString())>> : std::true_type
{
};

template <typename T>
void readAndPrint(ZstdReader &reader, T &packet)
{
    reader.read(packet);

    if constexpr (has_toString<T>::value)
    {
        std::cout << packet.toString() << std::endl;
    }
    else if constexpr (std::is_same_v<T, PARTICIPANT_CODE>)
    {
        std::cout << static_cast<char>(packet) << std::endl;
    }
    else
    {
        std::cout << packet << std::endl;
    }
}

template <typename T>
void printQuoteCond(ZstdReader &reader, T &quote)
{
    if constexpr (std::is_same_v<T, Quote>)
    {
        std::cout << "QuoteCond3AndCond4: ";
        readAndPrint(reader, quote.m_quoteCond3AndCond4);
    }
}

template <typename TQuote, typename TSnapshot>
void fillQuoteFromSnapshot(TQuote &quote, TSnapshot &snapshot)
{
    quote.m_bidPrice = snapshot.m_bidPrice;
    quote.m_bidSize = snapshot.m_bidSize;

    quote.m_askPrice = snapshot.m_askPrice;
    quote.m_askSize = snapshot.m_askSize;

    if constexpr (std::is_same_v<TSnapshot, Snapshot>)
    {
        quote.m_bidPartCode = snapshot.m_bidPartCode;
        quote.m_askPartCode = snapshot.m_askPartCode;
    }
}

int main(int argc, char *argv[])
{
    try
    {
        const std::string filepath = argv[1];
        std::cout << "Parsing File: " << filepath << std::endl;
        ZstdReader reader(filepath);
        MessageHeader header{};
        SnapshotT snapshot{};
        QuoteT quote{};
        Trade trade{};
        Refresh refresh{};
        Stats stats{};

        while (true)
        {
            if (!reader.read(header))
            {
                break;
            }

            std::cout << header.toString() << std::endl;
            std::cout << "Local Receive Timestamp: " << humanReadable<TIMESTAMP_TYPE::EDT>(header.m_localRecvTimestampNs) << std::endl;
            std::cout << "Exchange Timestamp: " << humanReadable<TIMESTAMP_TYPE::EDT>(header.m_exchangeTimestampNs) << std::endl;

            switch (header.m_actionTypeAndQuoteMask.getActionType())
            {
            case ACTION_TYPE::Snapshot:
                readAndPrint(reader, snapshot);
                fillQuoteFromSnapshot(quote, snapshot);
                stats.registerUpdate(header, snapshot);
                break;

            case ACTION_TYPE::Trade:
                readAndPrint(reader, trade);
                stats.registerUpdate(header, trade);
                break;

            case ACTION_TYPE::Refresh:
                readAndPrint(reader, refresh);
                stats.registerUpdate(header, refresh);
                quote.m_bidPrice = refresh.m_bidPrice;
                quote.m_bidSize = refresh.m_bidSize;
                quote.m_askPrice = refresh.m_askPrice;
                quote.m_askSize = refresh.m_askSize;
                break;

            case ACTION_TYPE::Quote:
            {
                if (header.m_actionTypeAndQuoteMask.hasBidPrice())
                {
                    std::cout << "Bid Price: ";
                    readAndPrint(reader, quote.m_bidPrice);
                    std::cout << "Bid Part Code: ";
                    readAndPrint(reader, quote.m_bidPartCode);
                }

                if (header.m_actionTypeAndQuoteMask.hasBidSize())
                {
                    std::cout << "Bid Size: ";
                    readAndPrint(reader, quote.m_bidSize);
                }

                if (header.m_actionTypeAndQuoteMask.hasAskPrice())
                {
                    std::cout << "Ask Price: ";
                    readAndPrint(reader, quote.m_askPrice);
                    std::cout << "Ask Part Code: ";
                    readAndPrint(reader, quote.m_askPartCode);
                }

                if (header.m_actionTypeAndQuoteMask.hasAskSize())
                {
                    std::cout << "Ask Size: ";
                    readAndPrint(reader, quote.m_askSize);
                }

                printQuoteCond(reader, quote);
                std::cout << "Difference Seconds: " << (header.m_localRecvTimestampNs - header.m_exchangeTimestampNs) / 1'000'000'000.0 << std::endl;

                stats.registerUpdate(header, quote);
                break;
            }

            default:
                break;
            }

            std::cout << "Orderbook: " << quote.toString() << std::endl
                      << std::endl;
        }

        std::cout << "File Parsing Completed - File: " << filepath << std::endl;
        std::cout << "Statistics: " << stats.toString() << std::endl;
        std::cout << "Checks: " << (stats.checksSuccessful() ? "SUCCESS" : "FAILED") << std::endl;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    return 0;
}