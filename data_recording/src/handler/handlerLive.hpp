#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "cfapi.h"
#include "handlerBase.hpp"
#include "dataRecordingStructs2.hpp"

namespace pt = boost::property_tree;

template <typename ProcessorT, typename Derived>
class HandlerLive : public HandlerBase<ProcessorT>, public cfapi::MessageEventHandler
{
private:
    Derived *getDerived()
    {
        return static_cast<Derived *>(this);
    }

public:
    HandlerLive(const pt::ptree &jsonObj, ProcessorT *processorPtr) : HandlerBase<ProcessorT>(jsonObj, processorPtr) {}

    void onMessageEvent(const cfapi::MessageEvent &event)
    {
        const std::string symbol = event.getSymbol();
        const auto eventType = event.getType();

        if ((symbol.empty() || symbol[0] == '.') && (eventType != cfapi::MessageEvent::IMAGE_COMPLETE))
        {
            return;
        }

        switch (eventType)
        {
        case cfapi::MessageEvent::STATUS:
            INFO("HandlerLive - OnMessageEvent - Status Code: {}, Status Code Str: {}", event.getStatusCode(), event.getStatusString());
            break;

        case cfapi::MessageEvent::REFRESH:
            getDerived()->onRefreshEvent(symbol, event);
            break;

        case cfapi::MessageEvent::UPDATE:
            getDerived()->onUpdateEvent(symbol, event);
            break;

        case cfapi::MessageEvent::IMAGE_PART:
            getDerived()->onImageEvent(symbol, event);
            break;

        case cfapi::MessageEvent::IMAGE_COMPLETE:
            getDerived()->onImageEvent(symbol, event);
            break;

        default:
            ERROR("HandlerLive - OnMessageEvent - Received Unknown Event");
            break;
        }
    }

    TimestampType dateTimeToNs(cfapi::DateTime dt)
    {
        std::tm tm{};
        tm.tm_year = dt.date().year() - 1900;
        tm.tm_mon = dt.date().month() - 1;
        tm.tm_mday = dt.date().day();
        tm.tm_hour = dt.time().hour();
        tm.tm_min = dt.time().minute();
        tm.tm_sec = dt.time().second();

        time_t epochSec = timegm(&tm);
        if (epochSec < 0)
        {
            return 0;
        }

        return static_cast<TimestampType>(epochSec) * 1000000000ULL + static_cast<TimestampType>(dt.time().millisecond()) * 1000000ULL + static_cast<TimestampType>(dt.time().microsecond()) * 1000ULL;
    }

    TimestampType dateTimeToEpoch(const uint64_t &yyyymmdd, const uint64_t &nanosSinceMidnight)
    {
        if (yyyymmdd == 0)
        {
            return 0;
        }

        const int year = static_cast<int>(yyyymmdd / 10000ULL);
        const int month = static_cast<int>((yyyymmdd / 100ULL) % 100ULL);
        const int day = static_cast<int>(yyyymmdd % 100ULL);

        std::tm tm{};
        tm.tm_year = year - 1900;
        tm.tm_mon = month - 1;
        tm.tm_mday = day;
        tm.tm_hour = 0;
        tm.tm_min = 0;
        tm.tm_sec = 0;

        const time_t epochSec = timegm(&tm);
        if (epochSec < 0)
        {
            return 0;
        }

        return static_cast<TimestampType>(epochSec) * 1000000000ULL + static_cast<TimestampType>(nanosSinceMidnight);
    }
};