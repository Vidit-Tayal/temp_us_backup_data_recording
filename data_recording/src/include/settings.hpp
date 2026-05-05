#pragma once

struct ContractDumpSettings
{
    static const bool m_enableMultiThreading = false;
    static const bool m_enableDebugMode = false;
};

struct DataRecorderSettings
{
    static const bool m_enableMultiThreading = true;
    static const bool m_enableDebugMode = false;
};

struct RawDataParserSettings
{
    static const bool m_enableMultiProcessing = true;
    static const bool m_enableCorePinning = true;
};