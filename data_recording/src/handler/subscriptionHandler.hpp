#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "cfapi.h"
#include "handlerLive.hpp"
#include "ctfTokens.hpp"
#include "dataRecordingStructs2.hpp"

namespace pt = boost::property_tree;

template <typename ProcessorT>
class SubscriptionHandler : public HandlerLive<ProcessorT, SubscriptionHandler<ProcessorT>>
{
private:
    static PARTICIPANT_CODE parseParticipantCode(const std::string &participantCodeStr)
    {
        if (participantCodeStr.empty())
        {
            return PARTICIPANT_CODE::NO_EXCHANGE;
        }

        return static_cast<PARTICIPANT_CODE>(participantCodeStr[0]);
    }

public:
    SubscriptionHandler(const pt::ptree &jsonObj, ProcessorT *processorPtr) : HandlerLive<ProcessorT, SubscriptionHandler<ProcessorT>>(jsonObj, processorPtr) {}

    void onRefreshEvent(const std::string &symbol, const cfapi::MessageEvent &event)
    {
        if (symbol.empty() || symbol[0] == '.')
        {
            return;
        }

        MessageHeader header{};
        header.m_localRecvTimestampNs = getCurrTimestamp<TIMESTAMP_TYPE::UTC>();

        Refresh refresh{};
        bool hasUpdate = false;

        uint64_t tradeOfficialDate = 0;
        uint64_t tradeOfficialTime = 0;

        cfapi::MessageReader &rdr = event.getReader();
        while (rdr.next() != cfapi::MessageReader::END_OF_MESSAGE)
        {
            switch (rdr.getTokenNumber())
            {
            case TOKEN_ASK_PRICE:
                refresh.m_askPrice = rdr.getValueAsDouble();
                hasUpdate = true;
                break;

            case TOKEN_ASK_SIZE:
                refresh.m_askSize = rdr.getValueAsInteger();
                hasUpdate = true;
                break;

            case TOKEN_BID_PRICE:
                refresh.m_bidPrice = rdr.getValueAsDouble();
                hasUpdate = true;
                break;

            case TOKEN_BID_SIZE:
                refresh.m_bidSize = rdr.getValueAsInteger();
                hasUpdate = true;
                break;

            case TOKEN_QUOTE_DATETIME:
                header.m_exchangeTimestampNs = this->dateTimeToNs(rdr.getValueAsDateTime());
                hasUpdate = true;
                break;

            case TOKEN_CURRENT_PRICE:
                refresh.m_tradePrice = rdr.getValueAsDouble();
                hasUpdate = true;
                break;

            case TOKEN_TRADE_VOL:
                refresh.m_tradeVol = rdr.getValueAsInteger();
                hasUpdate = true;
                break;

            case TOKEN_TRADE_OFFICIAL_DATE:
                tradeOfficialDate = static_cast<uint64_t>(rdr.getValueAsInteger());
                hasUpdate = true;
                break;

            case TOKEN_TRADE_OFFICIAL_TIME:
                tradeOfficialTime = static_cast<uint64_t>(rdr.getValueAsInteger());
                hasUpdate = true;
                break;

            default:
                break;
            }
        }

        // some checks
        if (!hasUpdate)
        {
            return;
        }

        // send
        if (tradeOfficialDate && tradeOfficialTime)
        {
            refresh.m_tradeDateTimeNs = this->dateTimeToEpoch(tradeOfficialDate, tradeOfficialTime);
        }

        header.m_actionTypeAndQuoteMask.setActionType<ACTION_TYPE::Refresh>();
        this->m_processorPtr->template onUpdate(symbol, header, refresh);
    }

    void onUpdateEvent(const std::string &symbol, const cfapi::MessageEvent &event)
    {
        if (symbol.empty() || symbol[0] == '.')
        {
            return;
        }

        MessageHeader header{};
        header.m_localRecvTimestampNs = getCurrTimestamp<TIMESTAMP_TYPE::UTC>();

        Trade trade{};
        Quote quote{};
        OpenInterest openInterest{};

        bool hasUpdate = false;
        bool hasBidPrice = false;
        bool hasBidSize = false;
        bool hasAskPrice = false;
        bool hasAskSize = false;
        bool hasTradePrice = false;
        bool hasTradeSize = false;
        bool hasQuoteTime = false;
        bool hasOpenInterest = false;
        bool hasQuoteCond = false;

        TimestampType tradeDateTimeNs = 0;

        cfapi::MessageReader &rdr = event.getReader();
        while (rdr.next() != cfapi::MessageReader::END_OF_MESSAGE)
        {
            hasUpdate = true;

            switch (rdr.getTokenNumber())
            {
            case TOKEN_BID_PRICE:
                quote.m_bidPrice = rdr.getValueAsDouble();
                hasBidPrice = true;
                break;
            case TOKEN_BID_PART_CODE:
                quote.m_bidPartCode = parseParticipantCode(rdr.getValueAsString());
                break;
            case TOKEN_BID_SIZE:
                quote.m_bidSize = rdr.getValueAsInteger();
                hasBidSize = true;
                break;
            case TOKEN_ASK_PRICE:
                quote.m_askPrice = rdr.getValueAsDouble();
                hasAskPrice = true;
                break;
            case TOKEN_ASK_PART_CODE:
                quote.m_askPartCode = parseParticipantCode(rdr.getValueAsString());
                break;
            case TOKEN_ASK_SIZE:
                quote.m_askSize = rdr.getValueAsInteger();
                hasAskSize = true;
                break;
            case TOKEN_QUOTE_DATETIME:
                header.m_exchangeTimestampNs = this->dateTimeToNs(rdr.getValueAsDateTime());
                hasQuoteTime = true;
                break;
            case TOKEN_QUOTE_COND3:
                quote.m_quoteCond3AndCond4.setQuoteCond3(rdr.getValueAsInteger());
                hasQuoteCond = true;
                break;
            case TOKEN_QUOTE_COND4:
                quote.m_quoteCond3AndCond4.setQuoteCond4(rdr.getValueAsInteger());
                hasQuoteCond = true;
                break;
            case TOKEN_TRADE_PRICE:
                trade.m_tradePrice = rdr.getValueAsDouble();
                hasTradePrice = true;
                break;
            case TOKEN_TRADE_SIZE:
                trade.m_tradeSize = rdr.getValueAsInteger();
                hasTradeSize = true;
                break;
            case TOKEN_TRADE_VOL:
                trade.m_tradeVol = rdr.getValueAsInteger();
                break;
            case TOKEN_TRADE_DATETIME:
                tradeDateTimeNs = this->dateTimeToNs(rdr.getValueAsDateTime());
                break;
            case TOKEN_TRADE_PART_CODE:
                trade.m_partCode = parseParticipantCode(rdr.getValueAsString());
                break;
            case TOKEN_OPEN_INTEREST:
                openInterest.m_openInterest = rdr.getValueAsInteger();
                hasOpenInterest = true;
                break;
            case TOKEN_PREV_OPEN_INTEREST:
                openInterest.m_prevOpenInterest = rdr.getValueAsInteger();
                break;
            case TOKEN_OPEN_INTEREST_CHANGE:
                openInterest.m_openInterestChange = rdr.getValueAsInteger();
                break;
            default:
                break;
            }
        }

        const bool isTrade = hasTradePrice && hasTradeSize;
        const bool hasAnyQuote = hasAskPrice || hasAskSize || hasBidPrice || hasBidSize || hasQuoteTime || hasQuoteCond;

        if (!hasUpdate || (!isTrade && !hasAnyQuote && !hasOpenInterest))
        {
            return;
        }

        if (hasOpenInterest)
        {
            header.m_actionTypeAndQuoteMask.setActionType<ACTION_TYPE::OpenInterest>();
            this->m_processorPtr->template onUpdate(symbol, header, openInterest);
            return;
        }

        if (isTrade)
        {
            header.m_exchangeTimestampNs = tradeDateTimeNs;
            header.m_actionTypeAndQuoteMask.setActionType<ACTION_TYPE::Trade>();
            this->m_processorPtr->template onUpdate(symbol, header, trade);
            return;
        }

        header.m_actionTypeAndQuoteMask.setActionType<ACTION_TYPE::Quote>();
        header.m_actionTypeAndQuoteMask.setQuoteMask(hasBidPrice, hasBidSize, hasAskPrice, hasAskSize);
        this->m_processorPtr->template onUpdate(symbol, header, quote);
    }

    void onImageEvent(const std::string &symbol, const cfapi::MessageEvent &event)
    {
        if (symbol.empty() || symbol[0] == '.')
        {
            return;
        }

        MessageHeader header{};
        header.m_localRecvTimestampNs = getCurrTimestamp<TIMESTAMP_TYPE::UTC>();

        Snapshot snapshot{};
        bool hasUpdate = false;

        cfapi::MessageReader &rdr = event.getReader();
        while (rdr.next() != cfapi::MessageReader::END_OF_MESSAGE)
        {
            switch (rdr.getTokenNumber())
            {
            case TOKEN_BID_PRICE:
                snapshot.m_bidPrice = rdr.getValueAsDouble();
                hasUpdate = true;
                break;
            case TOKEN_BID_SIZE:
                snapshot.m_bidSize = rdr.getValueAsInteger();
                hasUpdate = true;
                break;
            case TOKEN_BID_PART_CODE:
                snapshot.m_bidPartCode = parseParticipantCode(rdr.getValueAsString());
                break;
            case TOKEN_ASK_PRICE:
                snapshot.m_askPrice = rdr.getValueAsDouble();
                hasUpdate = true;
                break;
            case TOKEN_ASK_SIZE:
                snapshot.m_askSize = rdr.getValueAsInteger();
                hasUpdate = true;
                break;
            case TOKEN_ASK_PART_CODE:
                snapshot.m_askPartCode = parseParticipantCode(rdr.getValueAsString());
                break;
            case TOKEN_TRADE_PRICE:
                snapshot.m_tradePrice = rdr.getValueAsDouble();
                hasUpdate = true;
                break;
            case TOKEN_TRADE_SIZE:
                snapshot.m_tradeSize = rdr.getValueAsInteger();
                hasUpdate = true;
                break;
            case TOKEN_TRADE_VOL:
                snapshot.m_tradeVol = rdr.getValueAsInteger();
                hasUpdate = true;
                break;
            case TOKEN_QUOTE_DATETIME:
                header.m_exchangeTimestampNs = this->dateTimeToNs(rdr.getValueAsDateTime());
                hasUpdate = true;
                break;
            default:
                break;
            }
        }

        if (!hasUpdate)
        {
            return;
        }

        header.m_actionTypeAndQuoteMask.setActionType<ACTION_TYPE::Snapshot>();
        this->m_processorPtr->template onUpdate(symbol, header, snapshot);
    }
};