//prepare base class for the same adn 

#include "ZmqClient.hpp"
#include <iostream>
#include <nlohmann/json.hpp>
#include <thread>
#include <chrono>
#include <fstream>

namespace zmqclient {

ZmqClient::ZmqClient(zmq::context_t& ctx, const std::string& endpoint, const std::string& identity)
    : m_ctx(ctx),
      m_sock(ctx, zmq::socket_type::dealer),
      m_endpoint(endpoint),
      m_identity(identity),
      m_rcvTimeoutMs(2000),
      m_sndTimeoutMs(2000),
      m_lingerMs(0),
      m_connected(false),
      m_reconnectIvl(0),
      m_reconnectIvlMax(0),
      m_heartbeatIvl(0),
      m_heartbeatTimeout(0),
      m_heartbeatTtl(0) {}

ZmqClient::~ZmqClient() {
    close();
}

void ZmqClient::setTimeouts(int rcvTimeoutMs, int sndTimeoutMs, int lingerMs) {
    m_rcvTimeoutMs = rcvTimeoutMs;
    m_sndTimeoutMs = sndTimeoutMs;
    m_lingerMs = lingerMs;
}

bool ZmqClient::loadConfigFromFile(const std::string& path) {
    try {
        std::ifstream ifs(path);
        if (!ifs.is_open()) {
            std::cerr << "[ZmqClient] failed to open config file: " << path << std::endl;
            return false;
        }
        nlohmann::json j;
        ifs >> j;
        return loadConfigFromJson(j);
    } catch (const std::exception& e) {
        std::cerr << "[ZmqClient] loadConfigFromFile error: " << e.what() << std::endl;
        return false;
    }
}

bool ZmqClient::loadConfigFromJson(const nlohmann::json& j) {
    try {
        if (j.contains("rcv_timeout_ms")) m_rcvTimeoutMs = j.at("rcv_timeout_ms").get<int>();
        if (j.contains("snd_timeout_ms")) m_sndTimeoutMs = j.at("snd_timeout_ms").get<int>();
        if (j.contains("linger_ms"))     m_lingerMs = j.at("linger_ms").get<int>();

        if (j.contains("reconnect_ivl"))       m_reconnectIvl = j.at("reconnect_ivl").get<int>();
        if (j.contains("reconnect_ivl_max"))   m_reconnectIvlMax = j.at("reconnect_ivl_max").get<int>();
        if (j.contains("heartbeat_ivl"))       m_heartbeatIvl = j.at("heartbeat_ivl").get<int>();
        if (j.contains("heartbeat_timeout"))   m_heartbeatTimeout = j.at("heartbeat_timeout").get<int>();
        if (j.contains("heartbeat_ttl"))       m_heartbeatTtl = j.at("heartbeat_ttl").get<int>();

        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ZmqClient] loadConfigFromJson error: " << e.what() << std::endl;
        return false;
    }
}

bool ZmqClient::connect() {
    try {
        m_sock.set(zmq::sockopt::linger, m_lingerMs);
        m_sock.set(zmq::sockopt::rcvtimeo, m_rcvTimeoutMs);
        m_sock.set(zmq::sockopt::sndtimeo, m_sndTimeoutMs);

        // apply reconnection / heartbeat options if provided (non-zero)
        if (m_reconnectIvl > 0) {
            m_sock.set(zmq::sockopt::reconnect_ivl, m_reconnectIvl);
        }
        if (m_reconnectIvlMax > 0) {
            m_sock.set(zmq::sockopt::reconnect_ivl_max, m_reconnectIvlMax);
        }
        if (m_heartbeatIvl > 0) {
            m_sock.set(zmq::sockopt::heartbeat_ivl, m_heartbeatIvl);
        }
        if (m_heartbeatTimeout > 0) {
            m_sock.set(zmq::sockopt::heartbeat_timeout, m_heartbeatTimeout);
        }
        if (m_heartbeatTtl > 0) {
            m_sock.set(zmq::sockopt::heartbeat_ttl, m_heartbeatTtl);
        }

        if (!m_identity.empty()) {
            // prefer modern API; fallback to legacy if unavailable
            try {
                m_sock.set(zmq::sockopt::routing_id, m_identity);
            } catch (...) {
#if defined(ZMQ_IDENTITY)
                m_sock.setsockopt(ZMQ_IDENTITY, m_identity.c_str(), static_cast<size_t>(m_identity.size()));
#endif
            }
        }

        m_sock.connect(m_endpoint);
        m_connected = true;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[ZmqClient] connect failed: " << e.what() << std::endl;
        m_connected = false;
        return false;
    }
}

void ZmqClient::close() {
    if (!m_connected) return;
    try {
        m_sock.close();
    } catch (...) {}
    m_connected = false;
}

bool ZmqClient::sendRequest(const std::string& request) {
    if (!m_connected) return false;
    try {
        zmq::message_t msg(request.begin(), request.end());
        return static_cast<bool>(m_sock.send(msg, zmq::send_flags::none));
    } catch (const std::exception& e) {
        std::cerr << "[ZmqClient] sendRequest failed: " << e.what() << std::endl;
        return false;
    }
}

std::optional<std::string> ZmqClient::receiveResponse(int timeoutMs) {
    if (!m_connected) return std::nullopt;
    try {
        if (timeoutMs >= 0) {
            m_sock.set(zmq::sockopt::rcvtimeo, timeoutMs);
        }

        zmq::message_t reply;
        if (m_sock.recv(reply, zmq::recv_flags::none)) {
            return std::string(static_cast<char*>(reply.data()), reply.size());
        }
        return std::nullopt; // timeout or no data
    } catch (const std::exception& e) {
        std::cerr << "[ZmqClient] receiveResponse failed: " << e.what() << std::endl;
        return std::nullopt;
    }
}

bool ZmqClient::requestResponse(const std::string& request,
                                std::string& outResponse,
                                int timeoutMs) {
    // Reuse the generic implementation in ClientBase
    return ClientBase::requestResponse(request, outResponse, timeoutMs);
}

bool ZmqClient::requestResponseWithRetry(const std::string& request,
                                         std::string& outResponse,
                                         int timeoutMs,
                                         int retries,
                                         int backoffMs) {
    if (retries < 0) retries = 0;
    for (int attempt = 0; attempt <= retries; ++attempt) {
        if (attempt > 0) 
        {
            std::cerr << "[ZmqClient] retry attempt " << attempt << " for request\n";
        }
        if (requestResponse(request, outResponse, timeoutMs)) {
            return true;
        }
        if (attempt == retries) break;
        int64_t wait = static_cast<int64_t>(backoffMs) * (1LL << attempt);
        const int64_t maxWait = 5000;
        if (wait > maxWait) wait = maxWait;
        std::this_thread::sleep_for(std::chrono::milliseconds(wait));
    }
    return false;
}

} // namespace zmqclient