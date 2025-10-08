#pragma once

#include "ClientBase.hpp"
#include <string>
#include <optional>
#include <zmq.hpp>
#include <nlohmann/json.hpp>

namespace zmqclient {

class ZmqClient : public ClientBase {
public:
    // Use an existing context (recommended). identity optional (use unique per-thread id).
    ZmqClient(zmq::context_t& ctx, const std::string& endpoint, const std::string& identity = {});
    ~ZmqClient() override;

    // ClientBase overrides
    bool connect() override;

    // Close socket (safe to call multiple times).
    void close() override;

    // Send a request frame. Returns false on error.
    bool sendRequest(const std::string& request) override;

    // Receive a single response frame. Returns std::nullopt on timeout/error.
    std::optional<std::string> receiveResponse(int timeoutMs = 2000) override;

    // Convenience request-response: send then wait for reply.
    bool requestResponse(const std::string& request, std::string& outResponse, int timeoutMs = 2000) override;

    // Send request and wait for response with retries/backoff.
    // returns true on success, false if all attempts fail.
    // retries: number of additional attempts after the first (0 = single try).
    // backoffMs: base backoff in milliseconds (exponential backoff is applied).
    bool requestResponseWithRetry(const std::string& request,
                                  std::string& outResponse,
                                  int timeoutMs = 2000,
                                  int retries = 3,
                                  int backoffMs = 200) ;

    // Configure socket timeouts and linger before connect()
    void setTimeouts(int rcvTimeoutMs, int sndTimeoutMs, int lingerMs = 0) override;

    bool isConnected() const override { return m_connected; }

    // Configuration loader (JSON)
    bool loadConfigFromFile(const std::string& path);
    bool loadConfigFromJson(const nlohmann::json& j);

private:
    zmq::context_t& m_ctx;
    zmq::socket_t m_sock;
    std::string m_endpoint;
    std::string m_identity;
    int m_rcvTimeoutMs;
    int m_sndTimeoutMs;
    int m_lingerMs;
    bool m_connected;

    // reconnection / heartbeat options
    int m_reconnectIvl;
    int m_reconnectIvlMax;
    int m_heartbeatIvl;
    int m_heartbeatTimeout;
    int m_heartbeatTtl;
};

} // namespace zmqclient