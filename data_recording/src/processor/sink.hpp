#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "includes.hpp"

namespace pt = boost::property_tree;

class Sink
{
private:
public:
    std::string m_date;
    std::string m_outputDir;

    Sink(const pt::ptree &jsonObj)
    {
        m_date = jsonObj.get<std::string>("date", "TODAY");
        if (m_date == "TODAY")
        {
            m_date = getTodayDateDDMMYYYY();
        }

        std::filesystem::path baseDir = jsonObj.get<std::string>("output_dir");
        baseDir /= m_date;
        m_outputDir = baseDir.string() + "/";

        createDir(baseDir);
    }
};