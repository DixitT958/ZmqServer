#include "ClientBase.hpp"

namespace zmqclient {

bool ClientBase::requestResponse(const std::string& request,
                                 std::string& outResponse,
                                 int timeoutMs) {
    if (!sendRequest(request)) return false;
    auto resp = receiveResponse(timeoutMs);
    if (!resp) return false;
    outResponse = std::move(*resp);
    return true;
}

} // namespace zmqclient