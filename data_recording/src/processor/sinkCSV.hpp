#pragma once

#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <fstream>

#include "globalLoggerQuill.hpp"
#include "dataRecordingStructs2.hpp"
#include "includes.hpp"
#include "utils.hpp"

namespace pt = boost::property_tree;

struct SinkCSV
{
    std::string m_date;
    std::string m_outputDir;

    std::unordered_map<std::string, std::ofstream> m_symbolToOutFileMap;

    SinkCSV(const pt::ptree &jsonObj)
    {
        m_outputDir = jsonObj.get<std::string>("file_parser.output_dir");
    }

    void createOutFile(const std::string &symbol)
    {
        const std::string filepath = m_outputDir + "/" + getUnderlyingSymbol(symbol) + "/" + m_date + "/" + symbol + ".csv";

        createDirFromFilepath(filepath);

        auto [it, inserted] = m_symbolToOutFileMap.emplace(symbol, std::ofstream(filepath));

        if (!it->second.is_open())
        {
            ERROR("SinkCSV - Failed to open CSV file for writing - Symbol: {}", symbol);
            exit(EXIT_FAILURE);
        }
    }

    void init(const std::string &date)
    {
        m_date = date;
    }

    template <bool isFirstTimer, typename T>
    void onTimer(const TimestampType &timestamp, const std::string &symbol, const T &tick)
    {
        auto it = m_symbolToOutFileMap.find(symbol);
        if (it == m_symbolToOutFileMap.end())
        {
            createOutFile(symbol);
            it = m_symbolToOutFileMap.find(symbol);
        }

        if constexpr (isFirstTimer)
        {
            it->second << T::toCSVHeader() << "\n";
        }

        it->second << tick.toCSVRow(timestamp) << "\n";
    }

    ~SinkCSV()
    {
        for (auto &[symbol, outfile] : m_symbolToOutFileMap)
        {
            outfile.flush();
            outfile.close();
        }
    }
};