#pragma once

#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class MessageProcessor {
public:
    MessageProcessor() = default;
    json process(const std::string& rawMessage);
};