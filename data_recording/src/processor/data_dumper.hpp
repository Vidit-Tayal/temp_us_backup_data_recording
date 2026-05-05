#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "tick.hpp"
#include "dataRecordingStructs2.hpp"

namespace pt = boost::property_tree;

template <typename SinkT>
class DataDumper
{
private:
    thread_local SinkT m_sink;
    thread_local std::unordered_map<std::string, Tick> m_symbolToTickMap;

public:
    DataDumper(const pt::ptree &jsonObj) : m_sink(jsonObj)
    {
    }

    template <typename T>
    void onUpdate(const std::string &symbol, const MessageHeader &messageHeader, const T &packet) // overloaded
    {
        auto it = m_symbolToTickMap.find(symbol);
        if (it == m_symbolToTickMap.end())
        {
            auto [it2, inserted] = m_symbolToTickMap.emplace(symbol, Tick(symbol));
            it = it2;
        }

        it->onUpdate(messageHeader, packet);
    }

    template <bool isFirstTimer>
    void onTimer(const TimestampType &timestamp)
    {
        for (const auto &[symbol, tick] : m_symbolToTickMap)
        {
            m_sink.onTimer<isFirstTimer>(timestamp, symbol, tick);
            tick.reset();
        }
    }
};