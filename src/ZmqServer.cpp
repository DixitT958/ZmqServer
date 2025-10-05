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

bool ZmqServer::start() {
    if (m_running.exchange(true)) {
        std::cout << "[ZmqServer] Already running" << std::endl;
        return true;
    }

    try {
        m_socket.set(zmq::sockopt::linger, 0);      
        m_socket.set(zmq::sockopt::rcvtimeo, 100);  
        m_socket.set(zmq::sockopt::sndtimeo, 1000);  
        
        m_socket.bind(m_endpoint);
        
        m_workerThread = std::thread(&ZmqServer::runLoop, this);
        
        
        std::cout << "[ZmqServer] Started ROUTER on " << m_endpoint << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "[ZmqServer] Failed to start: " << e.what() << std::endl;
        m_running = false;
        return false;
    }
}

void ZmqServer::stop() {
    if (!m_running.exchange(false)) return;

    std::cout << "[ZmqServer] Stopping..." << std::endl;
    
    try {
        m_socket.close();
    } catch (...) {}
    
    if (m_workerThread.joinable()) {
        m_workerThread.join();
    }
    
    std::cout << "[ZmqServer] Stopped" << std::endl;
}

void ZmqServer::runLoop() {
    std::cout << "[ZmqServer] Worker thread started" << std::endl;
    
    if (m_coreId >= 0) {
        try {
            pinToCore(m_coreId);
        } catch (const std::exception& e) {
            std::cout << "[ZmqServer] Failed to pin thread: " << e.what() << std::endl;
        }
    }

    while (m_running.load()) {
        processMessages();
    }
    
    std::cout << "[ZmqServer] Worker thread finished" << std::endl;
}

void ZmqServer::processMessages() {
    zmq::pollitem_t items[] = {
        {static_cast<void*>(m_socket), 0, ZMQ_POLLIN, 0}
    };
    
    try {
        zmq::poll(items, 1, std::chrono::milliseconds(m_pollTimeoutMs));
        if (items[0].revents & ZMQ_POLLIN) {
            zmq::message_t clientIdMsg;
            zmq::message_t delimiterMsg;
            zmq::message_t requestMsg;
            
            if (m_socket.recv(clientIdMsg, zmq::recv_flags::none) &&
                m_socket.recv(delimiterMsg, zmq::recv_flags::none) &&
                m_socket.recv(requestMsg, zmq::recv_flags::none)) {
                
                std::string clientId(static_cast<char*>(clientIdMsg.data()), clientIdMsg.size());
                std::string request(static_cast<char*>(requestMsg.data()), requestMsg.size());
                
                std::cout << "[ZmqServer] Received from " << clientId << ": " << request << std::endl;
                
                if (m_requestHandler) {
                    std::string response = m_requestHandler(request);
                    
                    sendResponse(clientId, response);
                }
            }
        }
    } catch (const zmq::error_t& e) {
        if (m_running.load()) {
            std::cout << "[ZmqServer] Poll/recv error: " << e.what() << std::endl;
        }
    } catch (const std::exception& e) {
        std::cout << "[ZmqServer] Unexpected error: " << e.what() << std::endl;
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

void ZmqServer::pinToCore(int coreId) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(coreId, &cpuset);
    
    int result = pthread_setaffinity_np(m_workerThread.native_handle(), 
                                       sizeof(cpu_set_t), &cpuset);
    if (result != 0) {
        throw std::runtime_error("Failed to set thread affinity");
    }
    
    std::cout << "[ZmqServer] Thread pinned to core " << coreId << std::endl;
}