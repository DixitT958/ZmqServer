#include "../include/CommServerBase.hpp"
#include <iostream>

bool CommServerBase::start() {
    if (m_running.exchange(true)) {
        std::cout << "[CommServerBase] Already running" << std::endl;
        return true;
    }

    if (!onStart()) {
        m_running = false;
        return false;
    }

    m_workerThread = std::thread([this]() {
        // Apply CPU affinity if requested
        try { pinToCore(m_coreId); } catch (const std::exception& e) {
            std::cout << "[CommServerBase] Affinity set failed: " << e.what() << std::endl;
        }
        runLoop();
    });
    return true;
}

void CommServerBase::stop() {
    if (!m_running.exchange(false)) return;
    onStop();
    if (m_workerThread.joinable()) m_workerThread.join();
}

void CommServerBase::pinToCore(int coreId) {
    if (coreId < 0) return;
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(coreId, &cpuset);

    int result = pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
    if (result != 0) {
        throw std::runtime_error("Failed to set thread affinity");
    }
}


