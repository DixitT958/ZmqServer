#include "../include/ZmqServer.hpp"
#include "../include/MessageProcessor.hpp"
#include <iostream>
#include <thread>

int main() {
    std::cout << "=== Starting Message Processor Server ===" << std::endl;
    
    try {
        MessageProcessor processor; 
        ZmqServer server("tcp://localhost:5555");        
        // kafka server 
        server.setPollTimeout(50);           
        server.setThreadAffinity(2);         
        
        server.setRequestHandler([&processor](const std::string& request) {
            json response = processor.process(request);
            return response.dump();
        });
        
        if (!server.start()) {
            std::cerr << "Failed to start server" << std::endl;
            return 1;
        }
        
        
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}