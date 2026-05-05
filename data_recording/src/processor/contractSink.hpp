#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>
#include <fstream>

#include "sink.hpp"
#include "globalLoggerQuill.hpp"
#include "dataRecordingStructs2.hpp"

namespace pt = boost::property_tree;

class ContractSink : public Sink
{
private:
    std::string m_contractPath;
    std::ofstream m_contractFile;

public:
    ContractSink(const pt::ptree &jsonObj) : Sink(jsonObj)
    {
        m_contractPath = m_outputDir + "/" + "contract_" + m_date + ".csv";

        m_contractFile.open(m_contractPath, std::ios::out);

        if (!m_contractFile.is_open())
        {
            ERROR("ContractSink - Failed to open CSV file for writing: {}", m_contractPath);
            exit(EXIT_FAILURE);
        }

        m_contractFile << ContractStruct::csvHeader() << "\n";
        INFO("ContractSink - Contract File Path: {}", m_contractPath);
    }

    void onUpdate(const ContractStruct &contract)
    {
        INFO("ContractSink - onUpdate - Contract: {}", contract.toString());

        if (!m_contractFile.is_open())
        {
            ERROR("ContractSink - onUpdate - File is Not Open");
            return;
        }

        m_contractFile << contract.toCSVRow() << "\n";
    }
};