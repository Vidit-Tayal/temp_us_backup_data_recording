#pragma once

#include <string>
#include <filesystem>
#include <stdexcept>
#include <ctime>

#define OPT_CE_JAN 'A'
#define OPT_CE_DEC 'L'
#define MONTHS_IN_YEAR 12

struct TickerInfo
{
    std::string m_safeName;   // Filename: O__NVDA__26D02__100.0
    std::string m_underlying; // Symbol:   NVDA
};

inline TickerInfo processIceTicker(const std::string &ticker)
{
    TickerInfo tickerInfo;

    size_t backslashPos = ticker.find('\\', 2);
    tickerInfo.m_underlying = (backslashPos != std::string::npos) ? ticker.substr(2, backslashPos - 2) : ((ticker.length() > 2) ? ticker.substr(2) : "");

    tickerInfo.m_safeName.reserve(ticker.length() + 4); // Pre-allocate
    for (char c : ticker)
    {
        if (c == ':' || c == '\\' || c == '/')
            tickerInfo.m_safeName += "__";
        else
            tickerInfo.m_safeName += c;
    }

    return tickerInfo;
}

inline std::string getUnderlyingSymbol(const std::string &safeName)
{
    int firstDoubleUnder = safeName.find("__");
    if (firstDoubleUnder == std::string::npos)
    {
        return "";
    }

    int start = firstDoubleUnder + 2;

    int secondDoubleUnder = safeName.find("__", start);
    if (secondDoubleUnder == std::string::npos)
    {
        return safeName.substr(start);
    }

    return safeName.substr(start, secondDoubleUnder - start);
}

inline std::tm parseDDMMYYYY(const std::string &ddmmyyyy)
{
    const int dd = (ddmmyyyy[0] - '0') * 10 + (ddmmyyyy[1] - '0');
    const int mm = (ddmmyyyy[2] - '0') * 10 + (ddmmyyyy[3] - '0');
    const int yyyy = (ddmmyyyy[4] - '0') * 1000 + (ddmmyyyy[5] - '0') * 100 + (ddmmyyyy[6] - '0') * 10 + (ddmmyyyy[7] - '0');

    std::tm tm{};
    tm.tm_mday = dd;
    tm.tm_mon = mm - 1;       // std::tm month is 0-based
    tm.tm_year = yyyy - 1900; // std::tm year is years since 1900
    tm.tm_hour = 0;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;

    std::tm normalized = tm;
    if (std::mktime(&normalized) == -1)
    {
        throw std::invalid_argument("invalid date");
    }

    return normalized;
}

template <bool isCall>
inline void appendYYmddCode(std::string &out, int year, int month, int day)
{
    const int yy = year % 100;
    const char monthCode = static_cast<char>(OPT_CE_JAN + (month - 1) + (isCall ? 0 : MONTHS_IN_YEAR));

    out.push_back(static_cast<char>('0' + (yy / 10)));
    out.push_back(static_cast<char>('0' + (yy % 10)));
    out.push_back(monthCode);
    out.push_back(static_cast<char>('0' + (day / 10)));
    out.push_back(static_cast<char>('0' + (day % 10)));
}

inline std::string getDateStringExpression(const std::string &ddmmyyyy, const int numDays)
{
    std::tm curr = parseDDMMYYYY(ddmmyyyy);

    std::string out;
    out.reserve((numDays + 1) * 12);

    for (int dte = 0; dte <= numDays; ++dte)
    {
        const int year = curr.tm_year + 1900;
        const int month = curr.tm_mon + 1;
        const int day = curr.tm_mday;

        appendYYmddCode<true>(out, year, month, day);
        out.push_back('~');
        appendYYmddCode<false>(out, year, month, day);

        if (dte != numDays)
        {
            out.push_back('~');
        }

        curr.tm_mday += 1;

        if (std::mktime(&curr) == -1)
        {
            throw std::runtime_error("failed to normalize date");
        }
    }

    return out;
}
