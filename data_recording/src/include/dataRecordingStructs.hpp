#pragma once

#include <cstdint>
#include <sstream>
#include <string>

using PriceType = double;
using QtyType = int64_t;
using TimestampType = uint64_t;

#pragma pack(push, 1)
enum class ACTION_TYPE : uint8_t
{
    Snapshot = 0,
    Trade = 1,
    Quote = 2,
    QuoteDelta = 3,
    Refresh = 4
};

struct MessageHeader
{
    TimestampType m_localRecvTimestampNs = 0;         // Local receive timestamp in nanoseconds since Unix epoch UTC
    ACTION_TYPE m_actionType = ACTION_TYPE::Snapshot; // Type of payload written after header

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Local Receive Timestamp Ns: " << m_localRecvTimestampNs
            << ", Action Type: " << static_cast<uint16_t>(m_actionType);
        return oss.str();
    }
};

struct Snapshot
{
    PriceType m_tradePrice = 0.0;
    QtyType m_tradeSize = 0;
    TimestampType m_tradeDateTimeNs = 0;
    QtyType m_tradeVol = 0;

    PriceType m_askPrice = 0.0;
    QtyType m_askSize = 0;
    PriceType m_bidPrice = 0.0;
    QtyType m_bidSize = 0;

    TimestampType m_activityDateTimeNs = 0;
    TimestampType m_quoteDateTimeNs = 0;

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Trade Price: " << m_tradePrice
            << ", Trade Size: " << m_tradeSize
            << ", Trade Date Time Ns: " << m_tradeDateTimeNs
            << ", Trade Volume: " << m_tradeVol
            << ", Ask Price: " << m_askPrice
            << ", Ask Size: " << m_askSize
            << ", Bid Price: " << m_bidPrice
            << ", Bid Size: " << m_bidSize
            << ", Activity Date Time Ns: " << m_activityDateTimeNs
            << ", Quote Date Time Ns: " << m_quoteDateTimeNs;
        return oss.str();
    }
};

// Quote presence mask
#define QUOTE_HAS_ASK_PRICE (1ULL << 0)
#define QUOTE_HAS_ASK_SIZE (1ULL << 1)
#define QUOTE_HAS_BID_PRICE (1ULL << 2)
#define QUOTE_HAS_BID_SIZE (1ULL << 3)

struct Quote
{
    uint8_t m_presenceMask = 0;             // Presence bitmask for quote fields
    PriceType m_askPrice = 0.0;             // Ask price
    QtyType m_askSize = 0;                  // Ask size
    PriceType m_bidPrice = 0.0;             // Bid price
    QtyType m_bidSize = 0;                  // Bid size
    TimestampType m_activityDateTimeNs = 0; // Activity timestamp in nanoseconds since Unix epoch UTC
    TimestampType m_quoteDateTimeNs = 0;    // Quote timestamp in nanoseconds since Unix epoch UTC

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Presence Mask: " << static_cast<int>(m_presenceMask);

        if (m_presenceMask & QUOTE_HAS_ASK_PRICE)
            oss << ", Ask Price: " << m_askPrice;
        if (m_presenceMask & QUOTE_HAS_ASK_SIZE)
            oss << ", Ask Size: " << m_askSize;
        if (m_presenceMask & QUOTE_HAS_BID_PRICE)
            oss << ", Bid Price: " << m_bidPrice;
        if (m_presenceMask & QUOTE_HAS_BID_SIZE)
            oss << ", Bid Size: " << m_bidSize;
        if (m_presenceMask & QUOTE_HAS_ACTIVITY_TIME)
            oss << ", Activity Date Time Ns: " << m_activityDateTimeNs;
        if (m_presenceMask & QUOTE_HAS_QUOTE_TIME)
            oss << ", Quote Date Time Ns: " << m_quoteDateTimeNs;

        return oss.str();
    }
};

struct Trade
{
    PriceType m_tradePrice = 0.0;           // Last trade price
    QtyType m_tradeSize = 0;                // Last trade size
    TimestampType m_tradeDateTimeNs = 0;    // Trade timestamp in nanoseconds since Unix epoch UTC
    QtyType m_tradeVol = 0;                 // Cumulative traded volume
    TimestampType m_activityDateTimeNs = 0; // Last activity timestamp in nanoseconds since Unix epoch UTC
    uint64_t m_tradeOfficialTime = 0;       // Exchange official trade time as published by feed
    uint64_t m_rnrEndExchSeq = 0;           // Official sequence number provided by the exchange

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Trade Price: " << m_tradePrice
            << ", Trade Size: " << m_tradeSize
            << ", Trade Date Time Ns: " << m_tradeDateTimeNs
            << ", Trade Volume: " << m_tradeVol
            << ", Activity Date Time Ns: " << m_activityDateTimeNs
            << ", Trade Official Time: " << m_tradeOfficialTime
            << ", RNR End Exchange Sequence: " << m_rnrEndExchSeq;
        return oss.str();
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

struct Refresh
{
    PriceType m_askPrice = 0.0;
    QtyType m_askSize = 0;
    PriceType m_bidPrice = 0.0;
    QtyType m_bidSize = 0;

    PriceType m_tradePrice = 0.0;
    QtyType m_tradeVol = 0;

    TimestampType m_quoteDateTimeNs = 0;
    TimestampType m_activityDateTimeNs = 0;
    TimestampType m_tradeDateTimeNs = 0;

    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Ask Price: " << m_askPrice
            << ", Ask Size: " << m_askSize
            << ", Bid Price: " << m_bidPrice
            << ", Bid Size: " << m_bidSize
            << ", Trade Price: " << m_tradePrice
            << ", Trade Volume: " << m_tradeVol
            << ", Quote Date Time Ns: " << m_quoteDateTimeNs
            << ", Activity Date Time Ns: " << m_activityDateTimeNs
            << ", Trade Date Time Ns: " << m_tradeDateTimeNs;
        return oss.str();
    }
};

struct ShmStruct
{
    uint64_t m_localReceiveTimestamp = 0;
    ACTION_TYPE m_actionType;
    char m_symbol[30] = {0};
    char m_data[80] = {0};

    template <ACTION_TYPE ActionT, typename T>
    static ShmStruct create(const uint64_t &timestamp, const T &packet, const std::string &symbol)
    {
        ShmStruct shmStruct;
        shmStruct.m_localReceiveTimestamp = timestamp;
        shmStruct.m_actionType = ActionT;

        const size_t symLen = std::min(symbol.size(), sizeof(shmStruct.m_symbol) - 1);
        std::memcpy(shmStruct.m_symbol, symbol.c_str(), symLen);
        shmStruct.m_symbol[symLen] = '\0';

        static_assert(sizeof(T) <= sizeof(shmStruct.m_data), "packet too large for m_data");
        std::memcpy(shmStruct.m_data, &packet, sizeof(T));

        return shmStruct;
    }
};

#pragma pack(pop)
