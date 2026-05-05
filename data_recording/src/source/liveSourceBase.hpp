#pragma once

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

#include "cfapi.h"
#include "apiSessionHolder.hpp"
#include "source.hpp"
#include "globalLoggerQuill.hpp"
#include "globals.hpp"

namespace pt = boost::property_tree;

inline std::string getAuthStatusStr(cfapi::UserInfo &user)
{
    const cfapi::UserInfo::States state = user.getState();
    switch (state)
    {
    case cfapi::UserInfo::NOT_AUTHENTICATED:
        return "NOT_AUTHENTICATED";
    case cfapi::UserInfo::AUTHENTICATED:
        return "AUTHENTICATED";
    case cfapi::UserInfo::PARTIALLY_AUTHENTICATED:
        return "PARTIALLY_AUTHENTICATED";
    }
    return "UNDEFINED_AUTH_STATUS";
}

struct MyStatsEventHandler : public cfapi::StatisticsEventHandler
{
    void onStatisticsEvent(const cfapi::StatisticsEvent &event)
    {
        const auto msgsIn = event.getStat(cfapi::StatisticsEvent::MSGS_IN);
        const auto msgsOut = event.getStat(cfapi::StatisticsEvent::MSGS_OUT);
        const auto netMsgsOut = event.getStat(cfapi::StatisticsEvent::NET_MSGS_OUT);
        const auto dropped = event.getStat(cfapi::StatisticsEvent::DROP);
        const auto cspDropped = event.getStat(cfapi::StatisticsEvent::CSP_DROP);

        INFO("MyStatsEventHandler - Stats - MSGS_IN: {}; MSGS_OUT: {}; NET_MSGS_OUT: {}; DROP: {}; CSP_DROP: {}; "
             "PCT_FULL: {}/{}; IN_MSGS/SEC(100ms): {}/{}; IN_MSGS/SEC(1sec): {}/{}; "
             "OUT_MSGS/SEC(100ms): {}/{}; OUT_MSGS/SEC(1sec): {}/{}; "
             "NET_OUT_MSGS/SEC(100ms): {}/{}; NET_OUT_MSGS/SEC(1sec): {}/{}",
             msgsIn, msgsOut, netMsgsOut, dropped, cspDropped,
             event.getStat(cfapi::StatisticsEvent::PCT_FULL), event.getStat(cfapi::StatisticsEvent::PEAK_PCT_FULL),
             event.getStat(cfapi::StatisticsEvent::IN_MSGS_SEC_100MS), event.getStat(cfapi::StatisticsEvent::PEAK_IN_MSGS_SEC_100MS),
             event.getStat(cfapi::StatisticsEvent::IN_MSGS_SEC), event.getStat(cfapi::StatisticsEvent::PEAK_IN_MSGS_SEC),
             event.getStat(cfapi::StatisticsEvent::OUT_MSGS_SEC_100MS), event.getStat(cfapi::StatisticsEvent::PEAK_OUT_MSGS_SEC_100MS),
             event.getStat(cfapi::StatisticsEvent::OUT_MSGS_SEC), event.getStat(cfapi::StatisticsEvent::PEAK_OUT_MSGS_SEC),
             event.getStat(cfapi::StatisticsEvent::NET_OUT_MSGS_SEC_100MS), event.getStat(cfapi::StatisticsEvent::PEAK_NET_OUT_MSGS_SEC_100MS),
             event.getStat(cfapi::StatisticsEvent::NET_OUT_MSGS_SEC), event.getStat(cfapi::StatisticsEvent::PEAK_NET_OUT_MSGS_SEC));

        // INFO("MyStatsEventHandler - Auth Status: {}", getAuthStatusStr(event.getSession().getUserInfo()));
    }
};

struct MyUserEventHandler : public cfapi::UserEventHandler
{
    void onUserEvent(const cfapi::UserEvent &event)
    {
        cfapi::UserEvent::Types eventType = event.getType();

        switch (eventType)
        {
        case cfapi::UserEvent::AUTHORIZATION_FAILURE:
            ERROR("MyUserEventHandler - OnUserEvent - Login Failed - Return Code: {}, Return Code String: {}", event.getRetCode(), event.getRetCodeString().c_str());
            ERROR("SlackAllert - MyUserEventHandler - OnUserEvent - Login Failed - Return Code: {}, Return Code String: {}", event.getRetCode(), event.getRetCodeString().c_str());
            break;

        case cfapi::UserEvent::AUTHORIZATION_SUCCESS:
            INFO("MyUserEventHandler - OnUserEvent - Login Success - Return Code: {}, Return Code String: {}", event.getRetCode(), event.getRetCodeString().c_str());
            INFO("SlackAlert - MyUserEventHandler - OnUserEvent - Login Success - Return Code: {}, Return Code String: {}", event.getRetCode(), event.getRetCodeString().c_str());
            break;

        default:
            break;
        }

        INFO("MyUserEventHandler - OnUserEvent - Auth Status: {}", getAuthStatusStr(event.getSession().getUserInfo()));
    }
};

struct MySessionEventHandler : public cfapi::SessionEventHandler
{
    void onSessionEvent(const cfapi::SessionEvent &event)
    {
        const cfapi::SessionEvent::Types eventType = event.getType();

        switch (eventType)
        {
        case cfapi::SessionEvent::CFAPI_SESSION_UNAVAILABLE:
            ERROR("MySessionEventHandler - OnSessionEvent - Session Unavailable");
            ERROR("SlackAlert - MySessionEventHandler - OnSessionEvent - Session Unavailable");
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_ESTABLISHED:
            INFO("MySessionEventHandler - OnSessionEvent - Session Established");
            INFO("SlackAlert - MySessionEventHandler - OnSessionEvent - Session Established");
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_RECOVERY:
            INFO("MySessionEventHandler - OnSessionEvent - Session Recovery");
            INFO("SlackAlert - MySessionEventHandler - OnSessionEvent - Session Recovery");
            break;
        case cfapi::SessionEvent::CFAPI_CDD_LOADED:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI CDD Loaded");
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_RECOVERY_SOURCES:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session Recovery Sources - SourceID: {}", event.getSourceID());
            INFO("SlackAlert - MySessionEventHandler - OnSessionEvent - CFAPI Session Recovery Sources - SourceID: {}", event.getSourceID());
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_AVAILABLE_ALLSOURCES:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session Available All Sources - SourceID: {}", event.getSourceID());
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_AVAILABLE_SOURCES:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session Available Sources - SourceID: {}", event.getSourceID());
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_RECEIVE_QUEUE_ABOVE_THRESHOLD:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session Receive Queue Above Threshold - Queue Depth: {}", event.getQueueDepth());
            INFO("SlackAlert - MySessionEventHandler - OnSessionEvent - CFAPI Session Receive Queue Above Threshold - Queue Depth: {}", event.getQueueDepth());
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_RECEIVE_QUEUE_BELOW_THRESHOLD:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session Receive Queue Below Threshold - Queue Depth: {}", event.getQueueDepth());
            INFO("SlackAlert - MySessionEventHandler - OnSessionEvent - CFAPI Session Receive Queue Below Threshold - Queue Depth: {}", event.getQueueDepth());
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_JIT_START_CONFLATING:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session JIT Start Conflating");
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_JIT_STOP_CONFLATING:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session JIT Stop Conflating");
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_SOURCE_ADDED:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session Source Added - SourceId: {}", event.getSourceID());
            break;
        case cfapi::SessionEvent::CFAPI_SESSION_SOURCE_REMOVED:
            INFO("MySessionEventHandler - OnSessionEvent - CFAPI Session Source Removed - SourceId: {}", event.getSourceID());
            break;
        default:
            ERROR("MySessionEventHandler - OnSessionEvent - Unknown Session State");
            ERROR("SlackAlert - MySessionEventHandler - OnSessionEvent - Unknown Session State");
            break;
        }
    }
};

template <typename HandlerT, typename settings, typename Derived>
class LiveSessionSource : public Source<HandlerT>
{
private:
    std::string m_userid;
    std::string m_password;
    long m_maxUserThreads = 0;
    long m_maxCSPThreads = 0;
    long m_cspRecvQueueSizeMB = 0; // max recv queue size is 64MB per CSP (default is 1MB)
    std::vector<std::string> m_primaryConnList;
    std::vector<std::string> m_backupConnList;

    void executeCommands()
    {
        INFO("LiveSessionSource - Run - Executing Commands");

        ApiSessionHolder *api_session_holder = ApiSessionHolder::getInstance();
        if (!api_session_holder)
        {
            ERROR("LiveSessionSource - Execute Commands - ApiSessionHolder not created");
            exit(EXIT_FAILURE);
        }

        cfapi::Session &session = api_session_holder->getApiSession();
        cfapi::Request &request = session.createRequest();
        getDerived()->executeCommandsImpl(session, request);
        session.freeRequest(request);
    }

    Derived *getDerived()
    {
        return static_cast<Derived *>(this);
    }

public:
    int m_sourceId = 0;

    LiveSessionSource(const pt::ptree &jsonObj, HandlerT *handlerPtr) : Source<HandlerT>(jsonObj, handlerPtr)
    {
        std::signal(SIGINT, signalHandler);

        m_userid = jsonObj.get<std::string>("userid");
        m_password = jsonObj.get<std::string>("password");

        std::filesystem::path baseDir = jsonObj.get<std::string>("output_dir");
        baseDir /= this->m_date;
        this->m_outputDir = baseDir.string() + "/";

        createDir(baseDir);

        m_sourceId = jsonObj.get<int>("source_id");
        m_cspRecvQueueSizeMB = jsonObj.get<int>("csp_recv_queue_size_MB");

        if constexpr (settings::m_enableMultiThreading)
        {
            m_maxUserThreads = jsonObj.get<int>("max_user_threads", 0);
            m_maxCSPThreads = jsonObj.get<int>("max_csp_threads", 0);
        }

        for (const auto &[key, value] : jsonObj.get_child("primary_conn_list"))
        {
            const std::string ip = value.template get<std::string>("ip");
            const std::string port = value.template get<std::string>("port");
            m_primaryConnList.emplace_back(ip + ":" + port);
        }

        for (const auto &[key, value] : jsonObj.get_child("backup_conn_list"))
        {
            const std::string ip = value.template get<std::string>("ip");
            const std::string port = value.template get<std::string>("port");
            m_backupConnList.emplace_back(ip + ":" + port);
        }

        for (const auto &connStr : m_primaryConnList)
        {
            INFO("LiveSessionSource - Constructor - Primary Conn: {}", connStr);
        }
    }

    void run()
    {
        MyUserEventHandler userEventHandler;
        MySessionEventHandler sessionEventHandler;

        cfapi::APIFactory::getInstance()->initialize("sampleAppName", "1.0.0", settings::m_enableDebugMode, this->m_outputDir + "/cfApiLog.txt");
        cfapi::UserInfo &primaryUser = cfapi::APIFactory::getInstance()->createUserInfo(m_userid, m_password, userEventHandler);
        cfapi::Session &session = cfapi::APIFactory::getInstance()->createSession(primaryUser, sessionEventHandler);

        ApiSessionHolder *api_session_holder = ApiSessionHolder::createInstance(session);

        cfapi::SessionConfig &sessionConfig = session.getSessionConfig();
        if constexpr (settings::m_enableMultiThreading)
        {
            sessionConfig.set(cfapi::SessionConfig::MULTITHREADED_API_CONNECTIONS_BOOL, true);
            sessionConfig.set(cfapi::SessionConfig::MAX_USER_THREADS_LONG, m_maxUserThreads); // need to understand properly what this is
            sessionConfig.set(cfapi::SessionConfig::MAX_CSP_THREADS_LONG, m_maxCSPThreads);   // need to understand properly what this is
        }

        sessionConfig.set(cfapi::SessionConfig::WATCHLIST_BOOL, true);

        cfapi::ConnectionConfig &connectionConfig = session.getConnectionConfig();
        connectionConfig.set(cfapi::HostConfig::CONFLATION_INDICATOR_BOOL, false);

        connectionConfig.set(cfapi::HostConfig::QUEUE_SIZE_LONG, m_cspRecvQueueSizeMB);

        MyStatsEventHandler statsEH;
        session.registerStatisticsEventHandler(&statsEH, 30);

        for (const auto &primaryConnStr : m_primaryConnList)
        {
            cfapi::HostConfig &hostConfig = connectionConfig.getHostConfig(primaryConnStr);
            hostConfig.set(cfapi::HostConfig::BACKUP_BOOL, false);
            hostConfig.set(cfapi::HostConfig::COMPRESSION_BOOL, true);
        }

        for (const auto &primaryConnStr : m_backupConnList)
        {
            cfapi::HostConfig &hostConfig = connectionConfig.getHostConfig(primaryConnStr);
            hostConfig.set(cfapi::HostConfig::BACKUP_BOOL, true);
            hostConfig.set(cfapi::HostConfig::COMPRESSION_BOOL, true);
        }

        session.registerMessageEventHandler(this->m_handlerPtr);

        std::string failReason;
        if (!session.start(failReason))
        {
            CRITICAL("LiveSessionSource - Run - Could Not Start Session - Reason: {}", failReason);
            exit(EXIT_FAILURE);
        }

        CRITICAL("LiveSessionSource - Run - Session Started - Executing Commands Now");
        executeCommands();
        CRITICAL("LiveSessionSource - Run - Executed All Commands");

        // sleep till we receive exit signal
        while (!g_exitProgram.load(std::memory_order_acquire))
        {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        session.stop();
        INFO("LiveSessionSource - Received Exit Signal - Gracefully Exiting");

        ApiSessionHolder::getInstance()->destroyInstance();

        cfapi::APIFactory::getInstance()->destroySession(session);
        cfapi::APIFactory::getInstance()->destroyUserInfo(primaryUser);
        cfapi::APIFactory::getInstance()->uninitialize();
    }

    ~LiveSessionSource()
    {
        CRITICAL("LiveSessionSource - Destructor - Calling Sync");
        sync();
        CRITICAL("LiveSessionSource - Destructor - Sync Successful");
    }
};
