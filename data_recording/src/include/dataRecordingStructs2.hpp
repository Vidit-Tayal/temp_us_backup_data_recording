#pragma once

#include <cstdint>
#include <sstream>
#include <string>

#include "globalLoggerQuill.hpp"
#include "twoNibbles.hpp"

using PriceType = double;
using QtyType = int64_t;
using TimestampType = uint64_t;

#pragma pack(push, 1)
enum class ACTION_TYPE : uint8_t
{
    Snapshot = 0,
    Trade = 1,
    Quote = 2,
    // QuoteDelta = 3, // NOT NEEDED ANYMORE
    Refresh = 4,
    OpenInterest = 5
};

enum class PARTICIPANT_CODE : char
{
    NYSE_MKT_OPTIONS_EXCHANGE = 'a',
    BOSTON_OPTIONS_EXCHANGE = 'b',
    CHICAGO_BOARD_OPTIONS_EXCHANGE = 'c',
    MIAX_EMERALD = 'D',
    BATS_EDGX = 'e',
    ISE_GEMINI = 'h',
    INTERNATIONAL_SECURITIES_EXCHANGE = 'i',
    ISE_MERCURY = 'j',
    MIAMI_OPTIONS_EXCHANGE = 'm',
    NYSE_ARCA_OPTIONS_EXCHANGE = 'n',
    MIAX_PEARL = 'p',
    NASDAQ = 'q',
    MIAX_SAPPHIRE = 's',
    NASDAQ_OMX_BX = 't',
    MEMBERS_EXCHANGE_MEMX = 'u',
    CBOE_C2_OPTIONS = 'w',
    PHILADELPHIA_OPTIONS_EXCHANGE = 'x',
    BATS_OPTIONS = 'z',

    NO_EXCHANGE = 0
};

struct ActionTypeAndQuoteMask : public TwoNibbles
{
    ACTION_TYPE getActionType() const
    {
        return static_cast<ACTION_TYPE>(getLHS());
    }

    bool hasBidPrice() const
    {
        return rhsHas0001();
    }

    bool hasBidSize() const
    {
        return rhsHas0010();
    }

    bool hasAskPrice() const
    {
        return rhsHas0100();
    }

    bool hasAskSize() const
    {
        return rhsHas1000();
    }

    template <ACTION_TYPE actionType>
    void setActionType()
    {
        setLHS<static_cast<uint8_t>(actionType)>();
    }

    void setQuoteMask(const bool hasBidPrice, const bool hasBidSize, const bool hasAskPrice, const bool hasAskSize)
    {
        const uint8_t quoteMask = ((static_cast<uint8_t>(hasBidPrice) << 0) |
                                   (static_cast<uint8_t>(hasBidSize) << 1) |
                                   (static_cast<uint8_t>(hasAskPrice) << 2) |
                                   (static_cast<uint8_t>(hasAskSize) << 3));

        setRHS(quoteMask);
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "ActionType: " << static_cast<int>(getLHS())
            << ", QuoteMask: " << static_cast<int>(getRHS());
        return oss.str();
    }
};

struct QuoteCond3AndCond4 : public TwoNibbles
{
    static constexpr uint8_t QUOTE_COND3_DOUBLE_SIDED = 0;
    static constexpr uint8_t QUOTE_COND3_SINGLE_SIDED_BID = 1;
    static constexpr uint8_t QUOTE_COND3_SINGLE_SIDED_ASK = 2;
    static constexpr uint8_t QUOTE_COND3_NO_QUOTE = 3;

    static constexpr uint8_t INVALID_QUOTE = 15;

    static constexpr uint8_t QUOTE_COND4_NORMAL = 0;
    static constexpr uint8_t QUOTE_COND4_SINGLE_SIDED_EITHER_SIDE = 1;
    static constexpr uint8_t QUOTE_COND4_NO_QUOTE = 2;
    static constexpr uint8_t QUOTE_COND4_CROSSED_MARKET = 3;
    static constexpr uint8_t QUOTE_COND4_LOCKED_MARKET = 4;

    QuoteCond3AndCond4(const uint8_t quoteCond3, const uint8_t quoteCond4)
        : TwoNibbles(quoteCond3, quoteCond4) {}

    uint8_t getQuoteCond3() const
    {
        return getLHS();
    }

    uint8_t getQuoteCond4() const
    {
        return getRHS();
    }

    void setQuoteCond3(const uint8_t quoteCond3)
    {
        setLHS(quoteCond3);
    }

    void setQuoteCond4(const int64_t &quoteCond4)
    {
        setRHS(getQuoteCond4FromInt(quoteCond4));
    }

    uint8_t getQuoteCond4FromInt(const int64_t &quoteCond4)
    {
        switch (quoteCond4)
        {
        case 0:
            return QUOTE_COND4_NORMAL;

        case 1:
            return QUOTE_COND4_SINGLE_SIDED_EITHER_SIDE;

        case 3:
            return QUOTE_COND4_NO_QUOTE;

        case 43:
            return QUOTE_COND4_CROSSED_MARKET;

        case 54:
            return QUOTE_COND4_LOCKED_MARKET;

        default:
            ERROR("Subscription Handler - Get Quote Cond4 - Unknown Quote Cond4 Found - Value: {}", quoteCond4);
            ERROR("SlackAlert - Subscription Handler - Get Quote Cond4 - Unknown Quote Cond4 Found - Value: {}", quoteCond4);
            return INVALID_QUOTE;
        }
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "QuoteCond3: " << static_cast<int>(getQuoteCond3())
            << ", QuoteCond4: " << static_cast<int>(getQuoteCond4());
        return oss.str();
    }
};

struct MessageHeader
{
    TimestampType m_localRecvTimestampNs = 0;
    TimestampType m_exchangeTimestampNs = 0; // quote datetime
    ActionTypeAndQuoteMask m_actionTypeAndQuoteMask{};

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "MessageHeader{"
            << "LocalTS: " << m_localRecvTimestampNs
            << ", ExchangeTS: " << m_exchangeTimestampNs
            << ", " << m_actionTypeAndQuoteMask.toString()
            << "}";
        return oss.str();
    }
};

struct Snapshot_Before_21042026
{
    PriceType m_bidPrice = 0.0;
    QtyType m_bidSize = 0;
    PriceType m_askPrice = 0.0;
    QtyType m_askSize = 0;

    PriceType m_tradePrice = 0.0;
    QtyType m_tradeSize = 0;
    QtyType m_tradeVol = 0;

    std::string toString() const
    {
        std::ostringstream ss;
        ss << "Snapshot{Bid=" << m_bidPrice << " @ " << m_bidSize
           << ", Ask=" << m_askPrice << " @ " << m_askSize
           << ", Trade=" << m_tradePrice << " @ " << m_tradeSize
           << ", TradedVol=" << m_tradeVol << "}";
        return ss.str();
    }
};

struct Snapshot
{
    PriceType m_bidPrice = 0.0;
    QtyType m_bidSize = 0;
    PriceType m_askPrice = 0.0;
    QtyType m_askSize = 0;

    PriceType m_tradePrice = 0.0;
    QtyType m_tradeSize = 0;
    QtyType m_tradeVol = 0;

    PARTICIPANT_CODE m_bidPartCode = PARTICIPANT_CODE::NO_EXCHANGE;
    PARTICIPANT_CODE m_askPartCode = PARTICIPANT_CODE::NO_EXCHANGE;

    std::string toString() const
    {
        std::ostringstream ss;
        ss << "Snapshot{Bid=" << m_bidPrice << " @ " << m_bidSize
           << ", BidPartCode=" << static_cast<char>(m_bidPartCode)
           << ", Ask=" << m_askPrice << " @ " << m_askSize
           << ", AskPartCode=" << static_cast<char>(m_askPartCode)
           << ", Trade=" << m_tradePrice << " @ " << m_tradeSize
           << ", TradedVol=" << m_tradeVol << "}";
        return ss.str();
    }
};

struct Quote_Before_21042026
{
    PriceType m_bidPrice = 0.0;
    QtyType m_bidSize = 0;
    PriceType m_askPrice = 0.0;
    QtyType m_askSize = 0;
    PARTICIPANT_CODE m_bidPartCode = PARTICIPANT_CODE::NO_EXCHANGE;
    PARTICIPANT_CODE m_askPartCode = PARTICIPANT_CODE::NO_EXCHANGE;

    std::string toString() const
    {
        std::ostringstream ss;
        ss << "Quote{Bid=" << m_bidPrice << " @ " << m_bidSize
           << ", BidPartCode=" << static_cast<char>(m_bidPartCode)
           << ", Ask=" << m_askPrice << " @ " << m_askSize
           << ", AskPartCode=" << static_cast<char>(m_askPartCode)
           << ", CrossBook: " << ((m_bidPrice == 0 || m_askPrice == 0 || m_bidPartCode != m_askPartCode) ? false : (m_bidPrice >= m_askPrice))
           << "}";
        return ss.str();
    }
};

struct Quote
{
    PriceType m_bidPrice = 0.0;
    PARTICIPANT_CODE m_bidPartCode = PARTICIPANT_CODE::NO_EXCHANGE;
    QtyType m_bidSize = 0;

    PriceType m_askPrice = 0.0;
    PARTICIPANT_CODE m_askPartCode = PARTICIPANT_CODE::NO_EXCHANGE;
    QtyType m_askSize = 0;

    QuoteCond3AndCond4 m_quoteCond3AndCond4{QuoteCond3AndCond4::INVALID_QUOTE, QuoteCond3AndCond4::INVALID_QUOTE};

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Quote{"
            << "Bid=" << m_bidPrice << " @ " << m_bidSize
            << ", BidPartCode=" << static_cast<char>(m_bidPartCode)
            << ", Ask=" << m_askPrice << " @ " << m_askSize
            << ", AskPartCode=" << static_cast<char>(m_askPartCode)
            << ", QuoteCond3=" << static_cast<int>(m_quoteCond3AndCond4.getQuoteCond3())
            << ", QuoteCond4=" << static_cast<int>(m_quoteCond3AndCond4.getQuoteCond4())
            << ", CrossBook: " << ((m_bidPrice == 0 || m_askPrice == 0 || m_bidPartCode != m_askPartCode) ? false : (m_bidPrice >= m_askPrice))
            << "}";
        return oss.str();
    }
};

struct Trade
{
    PriceType m_tradePrice = 0.0;
    QtyType m_tradeSize = 0;
    QtyType m_tradeVol = 0;
    PARTICIPANT_CODE m_partCode = PARTICIPANT_CODE::NO_EXCHANGE;

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Trade{Price=" << m_tradePrice
            << ", Size=" << m_tradeSize
            << ", PartCode=" << static_cast<char>(m_partCode)
            << ", TotalTradedVol=" << m_tradeVol << "}";
        return oss.str();
    }
};

struct OpenInterest
{
    uint64_t m_openInterest = 0;
    uint64_t m_prevOpenInterest = 0;
    int64_t m_openInterestChange = 0;

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "OpenInterest{OpenInterest=" << m_openInterest
            << ", PrevOpenInterest=" << m_prevOpenInterest
            << ", OpenInterestChange=" << m_openInterestChange
            << "}";
        return oss.str();
    }
};

struct Refresh
{
    PriceType m_askPrice = 0.0;
    QtyType m_askSize = 0;
    PriceType m_bidPrice = 0.0;
    QtyType m_bidSize = 0;

    PriceType m_tradePrice = 0.0;
    QtyType m_tradeVol = 0;
    TimestampType m_tradeDateTimeNs = 0;

    std::string toString() const
    {
        std::ostringstream ss;
        ss << "Refresh{Ask=" << m_askPrice << " @ " << m_askSize
           << ", Bid=" << m_bidPrice << " @ " << m_bidSize
           << ", LastTradePrice=" << m_tradePrice
           << ", TotalTradedVol=" << m_tradeVol
           << ", LastTradeTimestamp=" << m_tradeDateTimeNs << "}";
        return ss.str();
    }
};

struct ShmStruct
{
    MessageHeader m_messageHeader{};
    char m_symbol[30] = {0};
    char m_data[120 - (sizeof(MessageHeader) + sizeof(m_symbol))] = {0};

    template <typename T>
    static ShmStruct create(const std::string &symbol, const MessageHeader &messageHeader, const T &packet)
    {
        ShmStruct shmStruct;
        shmStruct.m_messageHeader = messageHeader;

        const size_t symLen = std::min(symbol.size(), sizeof(shmStruct.m_symbol) - 1);
        std::memcpy(shmStruct.m_symbol, symbol.c_str(), symLen);
        shmStruct.m_symbol[symLen] = '\0';

        static_assert(sizeof(T) <= sizeof(shmStruct.m_data), "packet too large for m_data");
        std::memcpy(shmStruct.m_data, &packet, sizeof(T));

        return shmStruct;
    }
};

struct ContractStruct
{
    std::string m_symbol = "";
    int64_t m_entitlementCode = 0;                     // ENTITLEMENT.CODE(6)
    int64_t m_enumCurrency = 0;                        // ENUM.CURRENCY(270)
    int64_t m_displayPrecision = 0;                    // DISPLAY.PRECISION(280)
    uint32_t m_expirationDate = 0;                     // EXPIRATION.DATE(292) YYYYMMDD
    int64_t m_mktSegment = 0;                          // MKT.SEGMENT(352)
    double m_strikePrice = 0.0;                        // STRIKE.PRICE(423)
    int64_t m_contractSize = 0;                        // CONTRACT.SIZE(3015)
    int64_t m_enumContractUnits = 0;                   // ENUM.CONTRACT.UNITS(3016)
    std::string m_instrLocalType = "";                 // INSTR.LOCAL.TYPE(3042)
    std::string m_underlyingTicker = "";               // SYMBOL.UNDERLYING.TICKER(3083)
    int64_t m_enumSrcUnderlyingId = 0;                 // ENUM.SRC.UNDERLYING.ID(3130)
    int64_t m_enumInstrType = 0;                       // ENUM.INSTR.TYPE(3133)
    std::string m_localCode = "";                      // LOCAL.CODE(3170)
    std::string m_symbolExchTicker = "";               // SYMBOL.EXCH.TICKER(3172)
    std::string m_instrName = "";                      // INSTR.NAME2(3177)
    std::string m_micCode = "";                        // MIC.CODE(3240)
    std::string m_cfiCode = "";                        // CFI_CODE(3256)
    std::string m_putCallInd = "";                     // PUT.CALL.IND(3350)
    std::string m_variableTickSize = "";               // VARIABLE.TICK.SIZE(3366)
    std::string m_operatingMic = "";                   // OPERATING.MIC(3512)
    uint32_t m_firstTradingDate = 0;                   // FIRST.TRADING.DATE(3517) YYYYMMDD
    std::string m_fundRecordStatus = "";               // FUND.RECORD.STATUS(3666)
    std::string m_bloombergSecurityDescription = "";   // BLOOMBERG.SECURITY.DESCRIPTION(3829)
    std::string m_optionExpiryType = "";               // OPTION.EXPIRY.TYPE(3921)
    int64_t m_enumBloombergSecurityType = 0;           // ENUM.BLOOMBERG.SECURITY.TYPE(3942)
    int64_t m_enumBloombergSectorDesc = 0;             // ENUM.BLOOMBERG.SECTOR.DESC(3943)
    std::string m_bloombergExchCode = "";              // BLOOMBERG.EXCH.CODE(3945)
    std::string m_bloombergSecNumDes = "";             // BLOOMBERG.SEC.NUM.DES(3947)
    std::string m_symbolBloombergTicker = "";          // SYMBOL.BLOOMBERG.TICKER(3950)
    std::string m_bloombergGlobalId = "";              // BLOOMBERG.GLOBAL_ID(3952)
    std::string m_bloombergGlobalIdComp = "";          // BLOOMBERG.GLOBAL_ID.COMP(3953)
    std::string m_instrLocalType2 = "";                // INSTR.LOCAL.TYPE2(3954)
    std::string m_symbolEsignalTicker = "";            // SYMBOL.ESIGNAL.TICKER(3958)
    int64_t m_enumExpirationCycle = 0;                 // ENUM.EXPIRATION.CYCLE(3963)
    std::string m_productRoot = "";                    // PRODUCT.ROOT(3974)
    int64_t m_multiplier = 0;                          // MULTIPLIER(4010)
    std::string m_bloombergSecurityName = "";          // BLOOMBERG.SECURITY.NAME(4260)
    std::string m_bloombergSecurityType2 = "";         // BLOOMBERG.SECURITY.TYPE2(4262)
    std::string m_symbolBloombergCompositeTicker = ""; // SYMBOL.BLOOMBERG.COMPOSITE.TICKER(4280)

    static std::string escapeCSV(const std::string &s)
    {
        bool needQuotes = false;
        std::string out;
        out.reserve(s.size() + 8);

        for (char c : s)
        {
            if (c == '"' || c == ',' || c == '\n' || c == '\r')
                needQuotes = true;

            if (c == '"')
                out += "\"\"";
            else
                out += c;
        }

        if (needQuotes)
            return "\"" + out + "\"";
        return out;
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Symbol: " << m_symbol
            << ", Entitlement Code: " << m_entitlementCode
            << ", Currency: " << m_enumCurrency
            << ", Display Precision: " << m_displayPrecision
            << ", Expiration Date: " << m_expirationDate
            << ", Market Segment: " << m_mktSegment
            << ", Strike Price: " << m_strikePrice
            << ", Contract Size: " << m_contractSize
            << ", Contract Units: " << m_enumContractUnits
            << ", Instrument Local Type: " << m_instrLocalType
            << ", Underlying Ticker: " << m_underlyingTicker
            << ", Source Underlying Id: " << m_enumSrcUnderlyingId
            << ", Instrument Type: " << m_enumInstrType
            << ", Local Code: " << m_localCode
            << ", Exchange Ticker: " << m_symbolExchTicker
            << ", Instrument Name: " << m_instrName
            << ", MIC Code: " << m_micCode
            << ", CFI Code: " << m_cfiCode
            << ", Put/Call: " << m_putCallInd
            << ", Variable Tick Size: " << m_variableTickSize
            << ", Operating MIC: " << m_operatingMic
            << ", First Trading Date: " << m_firstTradingDate
            << ", Fund Record Status: " << m_fundRecordStatus
            << ", Bloomberg Security Description: " << m_bloombergSecurityDescription
            << ", Option Expiry Type: " << m_optionExpiryType
            << ", Bloomberg Security Type: " << m_enumBloombergSecurityType
            << ", Bloomberg Sector: " << m_enumBloombergSectorDesc
            << ", Bloomberg Exchange Code: " << m_bloombergExchCode
            << ", Bloomberg Security Number Description: " << m_bloombergSecNumDes
            << ", Bloomberg Ticker: " << m_symbolBloombergTicker
            << ", Bloomberg Global Id: " << m_bloombergGlobalId
            << ", Bloomberg Global Id Composite: " << m_bloombergGlobalIdComp
            << ", Instrument Local Type 2: " << m_instrLocalType2
            << ", Esignal Ticker: " << m_symbolEsignalTicker
            << ", Expiration Cycle: " << m_enumExpirationCycle
            << ", Product Root: " << m_productRoot
            << ", Multiplier: " << m_multiplier
            << ", Bloomberg Security Name: " << m_bloombergSecurityName
            << ", Bloomberg Security Type 2: " << m_bloombergSecurityType2
            << ", Bloomberg Composite Ticker: " << m_symbolBloombergCompositeTicker;
        return oss.str();
    }

    std::string toCSVRow() const
    {
        std::ostringstream oss;
        oss << m_symbol << ','
            << m_entitlementCode << ','
            << m_enumCurrency << ','
            << m_displayPrecision << ','
            << m_expirationDate << ','
            << m_mktSegment << ','
            << m_strikePrice << ','
            << m_contractSize << ','
            << m_enumContractUnits << ','
            << escapeCSV(m_instrLocalType) << ','
            << escapeCSV(m_underlyingTicker) << ','
            << m_enumSrcUnderlyingId << ','
            << m_enumInstrType << ','
            << escapeCSV(m_localCode) << ','
            << escapeCSV(m_symbolExchTicker) << ','
            << escapeCSV(m_instrName) << ','
            << escapeCSV(m_micCode) << ','
            << escapeCSV(m_cfiCode) << ','
            << escapeCSV(m_putCallInd) << ','
            << escapeCSV(m_variableTickSize) << ','
            << escapeCSV(m_operatingMic) << ','
            << m_firstTradingDate << ','
            << escapeCSV(m_fundRecordStatus) << ','
            << escapeCSV(m_bloombergSecurityDescription) << ','
            << escapeCSV(m_optionExpiryType) << ','
            << m_enumBloombergSecurityType << ','
            << m_enumBloombergSectorDesc << ','
            << escapeCSV(m_bloombergExchCode) << ','
            << escapeCSV(m_bloombergSecNumDes) << ','
            << escapeCSV(m_symbolBloombergTicker) << ','
            << escapeCSV(m_bloombergGlobalId) << ','
            << escapeCSV(m_bloombergGlobalIdComp) << ','
            << escapeCSV(m_instrLocalType2) << ','
            << escapeCSV(m_symbolEsignalTicker) << ','
            << m_enumExpirationCycle << ','
            << escapeCSV(m_productRoot) << ','
            << m_multiplier << ','
            << escapeCSV(m_bloombergSecurityName) << ','
            << escapeCSV(m_bloombergSecurityType2) << ','
            << escapeCSV(m_symbolBloombergCompositeTicker);
        return oss.str();
    }

    static std::string csvHeader()
    {
        return "symbol,entitlement_code,enum_currency,display_precision,expiration_date,mkt_segment,"
               "strike_price,contract_size,enum_contract_units,instr_local_type,underlying_ticker,"
               "enum_src_underlying_id,enum_instr_type,local_code,symbol_exch_ticker,instr_name,"
               "mic_code,cfi_code,put_call_ind,variable_tick_size,operating_mic,first_trading_date,"
               "fund_record_status,bloomberg_security_description,option_expiry_type,"
               "enum_bloomberg_security_type,enum_bloomberg_sector_desc,bloomberg_exch_code,"
               "bloomberg_sec_num_des,symbol_bloomberg_ticker,bloomberg_global_id,"
               "bloomberg_global_id_comp,instr_local_type2,symbol_esignal_ticker,"
               "enum_expiration_cycle,product_root,multiplier,bloomberg_security_name,"
               "bloomberg_security_type2,symbol_bloomberg_composite_ticker";
    }
};

#pragma pack(pop)