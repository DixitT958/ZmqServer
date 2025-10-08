#pragma once

#include <string>
#include <optional>

namespace zmqclient {

class ClientBase {
public:
    ClientBase() = default;
    virtual ~ClientBase() = default;

    // establish connection to backend (endpoint configured in concrete)
    virtual bool connect() = 0;

    // close connection / cleanup
    virtual void close() = 0;

    // send a request frame, return false on error
    virtual bool sendRequest(const std::string& request) = 0;

    // receive a single response frame (nullopt on timeout/error)
    virtual std::optional<std::string> receiveResponse(int timeoutMs = 2000) = 0;

    // convenience: send then wait for reply (returns false on any failure)
    virtual bool requestResponse(const std::string& request,
                                 std::string& outResponse,
                                 int timeoutMs = 2000);

    // configure timeouts/linger before connect()
    virtual void setTimeouts(int rcvTimeoutMs, int sndTimeoutMs, int lingerMs = 0) = 0;

    // connection state
    virtual bool isConnected() const = 0;
};

} // namespace zmqclient