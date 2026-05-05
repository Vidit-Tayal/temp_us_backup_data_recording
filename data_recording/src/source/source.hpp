#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "includes.hpp"

namespace pt = boost::property_tree;

template <typename HandlerT>
class Source
{
private:
public:
    std::string m_date;
    std::string m_outputDir;

    HandlerT *m_handlerPtr = nullptr;

    Source(const pt::ptree &jsonObj, HandlerT *handlerPtr) : m_handlerPtr(handlerPtr)
    {
        m_date = jsonObj.get<std::string>("date", "TODAY");
        if (m_date == "TODAY")
        {
            m_date = getTodayDateDDMMYYYY();
        }
    }
};
