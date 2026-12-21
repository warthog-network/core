#include "globals.hpp"
#include "crypto/crypto.hpp"
#include "general/is_testnet.hpp"
#include "general/logger/log_memory.hpp"
#include "spdlog/sinks/callback_sink.h"
#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/spdlog.h"
#include "transport/tcp/conman.hpp"
#include <chrono>

// global variables
std::atomic<bool> shutdownSignal;

namespace {

[[nodiscard]] auto create_log(std::string_view name, size_t sizeMegabytes = 5, size_t nFiles = 3)
{
    size_t max_size = 1048576 * sizeMegabytes;
    using namespace std::string_literals;
    auto filename { std::format("{}.log", name) };
    std::string path { (config().data.session / "logs" / filename).string() };
    // spdlog::info("Logging to {}", path);
    return spdlog::rotating_logger_mt(std::string(name), path, max_size, nFiles);
}

auto create_connection_logger()
{
    auto res { create_log("connections") };
    res->flush_on(spdlog::level::info);
    return res;
}
}

#ifdef DISABLE_LIBUV
#include "emscripten/proxying.h"
emscripten::ProxyingQueue globalProxyingQueue;
#endif

namespace {
Global globalinstance;
}

const Global& global()
{
    return globalinstance;
}

int init_config(int argc, char** argv)
{
    auto params { ConfigParams::from_args(argc, argv) };
    if (!params.has_value())
        return params.error();
    globalinstance.conf.emplace(std::move(params.value()));
    return 1;
};

const Config& config()
{
    return *globalinstance.conf;
}
Config& set_config()
{
    return *globalinstance.conf;
}

#ifndef DISABLE_LIBUV
HTTPEndpoint& http_endpoint()
{
    return *globalinstance.httpEndpoint;
};

void global_init(BatchRegistry* pbr, rxtx::Server* ts, PeerServer* pps, ChainServer* pcs, TCPConnectionManager* pcm, WSConnectionManager* wcm, Eventloop* pel, HTTPEndpoint* httpEndpoint)
#else
void global_init(BatchRegistry* pbr, rxtx::Server* ts, PeerServer* pps, ChainServer* pcs, Eventloop* pel)
#endif
{
#ifndef DISABLE_LIBUV
    globalinstance.conman = pcm;
    globalinstance.wsconman = wcm;
    globalinstance.httpEndpoint = httpEndpoint;
#endif
    globalinstance.batchRegistry = pbr;
    globalinstance.peerServer = pps;
    globalinstance.rxtxServer = ts;
    globalinstance.chainServer = pcs;
    globalinstance.core = pel;
    globalinstance.connLogger = create_connection_logger();
    globalinstance.syncdebugLogger = create_log("syncdebug");
    globalinstance.timingLogger.emplace(create_log("timing", 50, 10), create_log("longrunning", 50, 10));
    globalinstance.communicationLogger = create_log("communication", 50, 3);
};

namespace {
void initialize_logging()
{
    using namespace std::string_literals;
    using namespace std::chrono_literals;
    spdlog::flush_every(5s);
    auto callback_sink = std::make_shared<spdlog::sinks::callback_sink_mt>([](const spdlog::details::log_msg& msg) {
        logging::logMemory.add_entry(msg);
    });
    callback_sink->set_level(spdlog::level::debug);
    spdlog::default_logger()->sinks().push_back(callback_sink);
}

}

GlobalsSession::GlobalsSession()
{
    ECC_Start();
    initialize_logging();
}
GlobalsSession::~GlobalsSession()
{
    ECC_Stop();
    spdlog::shutdown();
}
