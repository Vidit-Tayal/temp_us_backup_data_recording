#pragma once

#include "cfapi.h"

class ApiSessionHolder
{
public:
    static ApiSessionHolder *createInstance(cfapi::Session &session)
    {
        if (inst == NULL)
            inst = new ApiSessionHolder(session);
        return inst;
    }

    void destroyInstance()
    {
        delete inst;
        inst = NULL;
    }

    static ApiSessionHolder *getInstance()
    {
        return inst;
    }

    cfapi::Session &getApiSession()
    {
        return m_session;
    }

private:
    ApiSessionHolder(cfapi::Session &session) : m_session(session) {}

    ApiSessionHolder(void);
    ~ApiSessionHolder(void) {};
    ApiSessionHolder(const ApiSessionHolder &);
    ApiSessionHolder &operator=(const ApiSessionHolder &);

    cfapi::Session &m_session;
    static ApiSessionHolder *inst;
};

inline ApiSessionHolder *ApiSessionHolder::inst = nullptr;
