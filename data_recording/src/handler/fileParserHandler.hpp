#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "handlerBase.hpp"
#include "zstdParser.hpp"

namespace pt = boost::property_tree;

template <typename ProcessorT>
class FileParserHandler : public HandlerBase<ProcessorT>
{
private:
public:
    FileParserHandler(const pt::ptree &jsonObj, ProcessorT *processorPtr) : HandlerBase<ProcessorT>(jsonObj, processorPtr) {}

    void processFile(const std::string &filepath)
    {
        ZstdReader reader(filepath);
        MessageHeader header;

        
    }
};