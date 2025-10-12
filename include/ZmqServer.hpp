#pragma once

#include <zmq.hpp>
#include <string>
#include <functional>
#include <chrono>
#include "CommServerBase.hpp"

class ZmqServer : public CommServerBase {
public:
    explicit ZmqServer(const std::string& endpoint);
    ~ZmqServer();

    void setPollTimeout(int timeoutMs) { m_pollTimeoutMs = timeoutMs; }

protected:
    bool onStart() override;
    void runLoop() override;
    void onStop() override;

private:
    void processMessages();
    void sendResponse(const std::string& clientId, const std::string& response);

    zmq::context_t m_context;
    zmq::socket_t m_socket;
    std::string m_endpoint;

    int m_pollTimeoutMs{100};
};