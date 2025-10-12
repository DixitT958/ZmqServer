#pragma once

#include <string>
#include <functional>
#include <atomic>
#include <thread>
#include <stdexcept>
#include <pthread.h>
#include <sched.h>

class CommServerBase {
public:
    using RequestHandler = std::function<std::string(const std::string& request)>;

    virtual ~CommServerBase() = default;

    void setRequestHandler(RequestHandler handler) { m_requestHandler = std::move(handler); }
    void setThreadAffinity(int coreId) { m_coreId = coreId; }

    bool start();
    void stop();
    bool isRunning() const { return m_running.load(); }

protected:
    virtual bool onStart() = 0;
    virtual void runLoop() = 0;
    virtual void onStop() {}

    void pinToCore(int coreId);

    RequestHandler m_requestHandler;
    std::atomic<bool> m_running{false};

private:
    int m_coreId{-1};
    std::thread m_workerThread;
};


