#pragma once

#include "globalLoggerQuill.hpp"
#include "dataRecordingStructs2.hpp"



// start with single file parsing, later expand this to multiprocessing using sample code fork()
class RawDataParser
{
private:
public:
    template <typename T>
    void onUpdate(const std::string &symbol, const MessageHeader &messageHeader, const T &packet)
    {
        INFO("RawDataParser - onUpdate - Symbol: {}, MessageHeader: {}, Packet: {}", symbol, messageHeader.toString(), packet.toString());
    }
};