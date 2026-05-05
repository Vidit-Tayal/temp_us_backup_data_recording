#pragma once

#include <string>

#include "dataRecordingStructs2.hpp"

#pragma pack(push, 1)
struct ShmData
{
    std::string m_symbol;
};

#pragma pack(pop)

class Tick // common for both live and sim
{
private:
    ShmData m_data;

public:
    Tick(const std::string &symbol)
    {
        m_data.m_symbol = symbol;
    }

    template <typename T>
    void onUpdate(const std::string &symbol, const MessageHeader &messageHeader, const T &packet) // overloaded
    {
        return;
    }

    void reset()
    {
        return;
    }

    static std::string toCSVHeader()
    {
        std::ostringstream oss;
        oss << "timestamp" << ","
            << "symbol";
        oss << "\n";
        return oss.str();
    }

    std::string toCSVRow(const TimestampType &timestamp) const
    {
        std::ostringstream oss;
        oss << timestamp << ","
            << m_data.m_symbol;
        oss << "\n";
        return oss.str();
    }
};
