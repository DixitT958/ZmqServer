#include "../include/ZmqServer.hpp"
#include <iostream>

ZmqServer::ZmqServer(const std::string& endpoint) 
    : m_context(1)
    , m_socket(m_context, zmq::socket_type::router) 
    , m_endpoint(endpoint) {
    std::cout << "[ZmqServer] Created ROUTER socket for: " << endpoint << std::endl;
}

ZmqServer::~ZmqServer() {
    stop();
    std::cout << "[ZmqServer] Destroyed" << std::endl;
}

bool ZmqServer::onStart() {
    try {
        m_socket.set(zmq::sockopt::linger, 0);
        m_socket.set(zmq::sockopt::rcvtimeo, 100);
        m_socket.set(zmq::sockopt::sndtimeo, 1000);
        m_socket.bind(m_endpoint);
        std::cout << "[ZmqServer] Started ROUTER on " << m_endpoint << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cout << "[ZmqServer] Failed to start: " << e.what() << std::endl;
        return false;
    }
}

void ZmqServer::onStop() {
    try { m_socket.close(); } catch (...) {}
}

void ZmqServer::runLoop() {
    std::cout << "[ZmqServer] Worker thread started" << std::endl;
    while (isRunning()) {
        processMessages();
    }
    std::cout << "[ZmqServer] Worker thread finished" << std::endl;
}

void ZmqServer::processMessages() {
    zmq::pollitem_t items[] = {
        { static_cast<void*>(m_socket), 0, ZMQ_POLLIN, 0 }
    };

    try {
        zmq::poll(items, 1, std::chrono::milliseconds(m_pollTimeoutMs));

        if (items[0].revents & ZMQ_POLLIN) 
        {
            std::vector<zmq::message_t> frames;
            while (true) 
            {
                zmq::message_t frame;
                if (!m_socket.recv(frame, zmq::recv_flags::none))
                    return;
                frames.push_back(std::move(frame));
                if (!m_socket.get(zmq::sockopt::rcvmore))
                    break;
            }

            if (frames.size() < 2) return;

            std::string clientId(static_cast<char*>(frames[0].data()), frames[0].size());
            std::string request(static_cast<char*>(frames.back().data()), frames.back().size());

            std::cout << "[ZmqServer] Received from " << clientId << ": " << request << std::endl;

            if (m_requestHandler) {
                std::string response;
                try 
                {
                    response = m_requestHandler(request);
                } 
                catch (const std::exception& e) 
                {
                    response = "{\"error\":\"" + std::string(e.what()) + "\",\"status\":\"error\"}";
                }

                m_socket.send(zmq::buffer(clientId), zmq::send_flags::sndmore);

                for (size_t i = 1; i < frames.size() - 1; ++i)
                    m_socket.send(frames[i], zmq::send_flags::sndmore);

                zmq::message_t replyMsg(response.begin(), response.end());
                m_socket.send(replyMsg, zmq::send_flags::none);

                std::cout << "[ZmqServer] Sent to " << clientId << ": " << response << std::endl;
            }
        }
    } 
    catch (const zmq::error_t& e) 
    {
        if (m_running.load())
            std::cerr << "[ZmqServer] Poll/recv error: " << e.what() << std::endl;
    } 
    catch (const std::exception& e) 
    {
        std::cerr << "[ZmqServer] Unexpected error: " << e.what() << std::endl;
    }
}

void ZmqServer::sendResponse(const std::string& clientId, const std::string& response) {
    try {
        m_socket.send(zmq::buffer(clientId), zmq::send_flags::sndmore);
        m_socket.send(zmq::buffer(""), zmq::send_flags::sndmore);  
        m_socket.send(zmq::buffer(response), zmq::send_flags::none);
        
        std::cout << "[ZmqServer] Sent to " << clientId << ": " << response << std::endl;
        
    } catch (const zmq::error_t& e) {
        std::cout << "[ZmqServer] Failed to send response: " << e.what() << std::endl;
    }
}