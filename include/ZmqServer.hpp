#pragma once

#include <zmq.hpp>
#include <string>
#include <atomic>
#include <thread>
#include <functional>
#include <chrono>
#include <pthread.h>
#include <sched.h>

class ZmqServer {
public:
    using RequestHandler = std::function<std::string(const std::string& request)>;
    
    explicit ZmqServer(const std::string& endpoint);
    ~ZmqServer();
    
    bool start();
    void stop();
    bool isRunning() const { return m_running.load(); }
    
    void setRequestHandler(RequestHandler handler) { m_requestHandler = handler; }
    void setPollTimeout(int timeoutMs) { m_pollTimeoutMs = timeoutMs; }
    void setThreadAffinity(int coreId) { m_coreId = coreId; }

private:
    void runLoop();
    void processMessages();
    void sendResponse(const std::string& clientId, const std::string& response);
    void pinToCore(int coreId);
    
    zmq::context_t m_context;
    zmq::socket_t m_socket;
    std::string m_endpoint;
    
    RequestHandler m_requestHandler;
    
    int m_pollTimeoutMs{100};
    int m_coreId{-1};
    
    std::atomic<bool> m_running{false};
    std::thread m_workerThread;
};