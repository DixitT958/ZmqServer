#include "../include/MessageProcessor.hpp"
#include <iostream>
#include <chrono>

json MessageProcessor::process(const std::string& rawMessage) {
    try {
        json message = json::parse(rawMessage);
        std::cout << "[MessageProcessor] Received JSON message: " << message.dump() << std::endl;

        return {
            {"status", "success"},
            {"received", message},
            {"timestamp", std::chrono::system_clock::now().time_since_epoch().count()}
        };

    } catch (const json::parse_error& e) {
        std::cout << "[MessageProcessor] JSON parse error: " << e.what() << std::endl;
        return {
            {"status", "error"},
            {"error", "Invalid JSON"},
            {"details", e.what()}
        };
    }
}

// event based 
// process -> json ( not )