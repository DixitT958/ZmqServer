#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <sstream>
#include <atomic>
#include <fstream>

#include "ZmqClient.hpp"
#include <zmq.hpp>
#include <nlohmann/json.hpp>

using namespace zmqclient;
using json = nlohmann::json;

static std::string make_identity(int worker_id) {
    std::ostringstream ss;
    ss << "client-" << worker_id << "-" 
       << std::chrono::steady_clock::now().time_since_epoch().count();
    return ss.str();
}

void worker_thread(zmq::context_t& ctx,
                   int id,
                   const std::string& endpoint,
                   const json& cfg,
                   int messages,
                   int interval_ms,
                   int retries,
                   int backoff_ms,
                   std::atomic<int>& completed) {
    std::string identity = make_identity(id);
    ZmqClient client(ctx, endpoint, identity);
    client.loadConfigFromJson(cfg);            // use parsed JSON, no file I/O per worker
    client.setTimeouts(2000, 2000, 0);
    if (!client.connect()) {
        std::cerr << "[" << identity << "] connect failed\n";
        ++completed;
        return;
    }

    for (int i = 0; i < messages; ++i) {
        json req = {
            {"type", "echo"},
            {"client_id", identity},
            {"seq", i},
            {"payload", "hello from client"}
        };
        std::string reqStr = req.dump();

        std::string resp;
        bool ok = client.requestResponseWithRetry(reqStr, resp, 2000, retries, backoff_ms);
        if (ok) {
            try {
                auto j = json::parse(resp);
                std::cout << "[" << identity << "] reply seq=" << i << " : " << j.dump() << std::endl;
            } catch (...) {
                std::cout << "[" << identity << "] non-json reply: " << resp << std::endl;
            }
        } else {
            std::cout << "[" << identity << "] no reply after retries seq=" << i << std::endl;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
    }

    client.close();
    ++completed;
}

int main(int argc, char** argv) {
    const std::string endpoint = (argc >= 2) ? argv[1] : "tcp://localhost:5555";
    int workers = (argc >= 3) ? std::stoi(argv[2]) : 4;
    int messages_per_worker = (argc >= 4) ? std::stoi(argv[3]) : 10;
    int interval_ms = (argc >= 5) ? std::stoi(argv[4]) : 250;
    int retries = (argc >= 6) ? std::stoi(argv[5]) : 3;
    int backoff_ms = (argc >= 7) ? std::stoi(argv[6]) : 200;

    // load config once
    json cfg;
    const std::string cfg_path = "/home/vinay/zmq/ZmqClient/src/config.json";
    std::ifstream ifs(cfg_path);
    if (ifs.is_open()) {
        try { ifs >> cfg; }
        catch (const std::exception& e) {
            std::cerr << "[main] failed to parse config: " << e.what() << "\n";
        }
    } else {
        std::cerr << "[main] config file not found at " << cfg_path << ", using defaults\n";
    }

    zmq::context_t ctx{1};
    std::vector<std::thread> threads;
    threads.reserve(workers);
    std::atomic<int> completed{0};

    for (int i = 0; i < workers; ++i) {
        threads.emplace_back(worker_thread, std::ref(ctx), i, endpoint,
                             std::cref(cfg), messages_per_worker, interval_ms,
                             retries, backoff_ms, std::ref(completed));
    }

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    std::cout << "All workers finished (" << completed.load() << "/" << workers << ")\n";
    return 0;
}
