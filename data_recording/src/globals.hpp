#pragma once

#include <atomic>

#include "globalLoggerQuill.hpp"

inline std::atomic<bool> g_exitProgram = false;

inline void signalHandler(const int sigNum)
{
    CRITICAL("Global - Signal Handler - Received SigNum: {} - Setting Exit Program True", sigNum);
    g_exitProgram.store(true, std::memory_order_release);
}