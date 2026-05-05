#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>
#include <fmt/compile.h>

#include "globalLoggerQuill.hpp"
#include "cfapi.h"
#include "utils.hpp"
#include "liveSourceBase.hpp"

namespace pt = boost::property_tree;
constexpr auto SYMBOL_WILDCARD_FORMAT = FMT_COMPILE("{{O:({})\\\\({}).*}}");

template <typename HandlerT, typename settings>
class ContractLoader : public LiveSessionSource<HandlerT, settings, ContractLoader<HandlerT, settings>>
{
private:
public:
    ContractLoader(const pt::ptree &jsonObj, HandlerT *handlerPtr) : LiveSessionSource<HandlerT, settings, ContractLoader<HandlerT, settings>>(jsonObj, handlerPtr) {}

    void executeCommandsImpl(cfapi::Session &session, cfapi::Request &request)
    {
        request.clearRequest();
        request.setCommand(cfapi::QUERYXREF);
        request.add(cfapi::ENUM_SRC_ID, this->m_sourceId);
        CRITICAL("ContractLoader - Execute Commands - Sending XRef Command for SrcId: {}", this->m_sourceId);

        int64_t reqHandle = request.generateTag();
        reqHandle = session.send(request);
        if (reqHandle == 0)
        {
            CRITICAL("ContractLoader - Execute Commands - Request Queue is Full - Need to wait for sometime");
        }
        else
        {
            CRITICAL("ContractLoader - Execute Commands - Command Sent Succesfully - Tag: {}", reqHandle);
        }
    }
};

template <typename HandlerT, typename settings>
class RawDataLoader : public LiveSessionSource<HandlerT, settings, RawDataLoader<HandlerT, settings>>
{
private:
    std::string m_symbolStringExpression;
    int m_numDays;

    void sendUserFilterTokens(cfapi::Session &session, cfapi::Request &request)
    {
        request.clearRequest();
        request.setCommand(cfapi::SELECTUSERFILTERTOKENS);
        request.add(cfapi::ENUM_SRC_ID, this->m_sourceId);

        CRITICAL("RawDataLoader - Execute Commands - Sending SelectUserFilterTokens - SrcId: {}", this->m_sourceId);
        for (const auto tokenNum : G_ALL_SUBSCRIPTION_TOKEN_NUMBERS)
        {
            CRITICAL("RawDataLoader - Execute Commands - Sending SelectUserFilterTokens - TokenNum: {}", tokenNum);
            request.add(cfapi::CTF_TOKEN_NUM, tokenNum);
        }

        int64_t reqHandle = request.generateTag();
        reqHandle = session.send(request);
        if (reqHandle == 0)
        {
            CRITICAL("RawDataLoader - Execute Commands - Request Queue is Full - Need to wait for sometime");
        }
        else
        {
            CRITICAL("RawDataLoader - Execute Commands - Command Sent Succesfully - Tag: {}", reqHandle);
        }
    }

    void sendSnapAndSubscribe(cfapi::Session &session, cfapi::Request &request)
    {
        request.clearRequest();
        request.setCommand(cfapi::QUERYSNAPANDSUBSCRIBEWILDCARD);
        request.add(cfapi::ENUM_SRC_ID, this->m_sourceId);
        const std::string dateStringExpression = getDateStringExpression(this->m_date, m_numDays);
        request.add(cfapi::SYMBOL_TICKER, fmt::format(SYMBOL_WILDCARD_FORMAT, m_symbolStringExpression, dateStringExpression));

        CRITICAL("RawDataLoader - Execute Commands - Sending QuerySnapAndSubscribeWildcard Command for SrcId: {}, Symbol String: {}, Date String: {}", this->m_sourceId, m_symbolStringExpression, dateStringExpression);
        int64_t reqHandle = request.generateTag();
        reqHandle = session.send(request);
        if (reqHandle == 0)
        {
            CRITICAL("RawDataLoader - Execute Commands - Request Queue is Full - Need to wait for sometime");
        }
        else
        {
            CRITICAL("RawDataLoader - Execute Commands - Command Sent Succesfully - Tag: {}", reqHandle);
        }
    }

public:
    RawDataLoader(const pt::ptree &jsonObj, HandlerT *handlerPtr) : LiveSessionSource<HandlerT, settings, RawDataLoader<HandlerT, settings>>(jsonObj, handlerPtr)
    {
        bool first = true;
        for (const auto &[key, value] : jsonObj.get_child("data_recording.underlying_ticker_list"))
        {
            const std::string &ticker = value.data();

            if (!first)
            {
                m_symbolStringExpression += '~';
            }

            m_symbolStringExpression += ticker;
            first = false;
        }

        m_numDays = jsonObj.get<int>("data_recording.num_days");
        INFO("RawDataLoader - Init - Symbol String Expression: {}, Num Days: {}", m_symbolStringExpression, m_numDays);
    }

    void executeCommandsImpl(cfapi::Session &session, cfapi::Request &request)
    {
        sendUserFilterTokens(session, request);
        sendSnapAndSubscribe(session, request);
    }
};