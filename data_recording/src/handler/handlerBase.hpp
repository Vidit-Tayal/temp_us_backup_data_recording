#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

namespace pt = boost::property_tree;

template <typename ProcessorT>
class HandlerBase
{
private:
public:
    ProcessorT *m_processorPtr = nullptr;

    HandlerBase(const pt::ptree &jsonObj, ProcessorT *processorPtr)
    {
        m_processorPtr = processorPtr;
    }
};
