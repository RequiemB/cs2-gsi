#pragma once

#include "config.hpp"
#include "decode.hpp"
#include <httplib.h>
#include <mutex>
#include <stdexcept>
#include <utility>

namespace gsi::detail {

class Receiver {
public:
    explicit Receiver(ListenerOptions options) : options_(std::move(options)) {
        if (options_.port < 1 || options_.port > 65535)
            throw std::invalid_argument("GSI listener port must be between 1 and 65535");
        server_.set_payload_max_length(1024 * 1024);
        // A single request worker preserves arrival order across decoding and callbacks.
        server_.new_task_queue = [] { return new httplib::ThreadPool(1, 64); };
        server_.Post("/", [this](const httplib::Request& request, httplib::Response& response) {
            auto wire = Json::parse(request.body, nullptr, false);
            if (!wire.is_object()) { response.status = 400; return; }
            if (!options_.auth_token.empty() &&
                text(field(field(wire, "auth"), "token")) != options_.auth_token) {
                response.status = 403;
                return;
            }
            wire.erase("auth");
            wire.erase("previously");
            wire.erase("added");
            accept_(std::move(wire));
            response.status = 204;
        });
    }

    template<class Accept, class Report>
    void run(Accept accept, Report report) {
        std::unique_lock<std::mutex> lock(run_mutex_, std::try_to_lock);
        if (!lock.owns_lock()) throw std::logic_error("Listener is already running");
        if (options_.auto_create_config) {
            const bool ready = options_.game_directory
                ? ensure_cfg(*options_.game_directory, options_.port, options_.auth_token)
                : ensure_cfg(options_.port, options_.auth_token);
            if (!ready) report(ListenerError{ErrorKind::CONFIGURATION, "Could not locate or create the CS2 GSI configuration"});
        }
        accept_ = std::move(accept);
        const bool served = server_.listen("127.0.0.1", options_.port);
        accept_ = {};
        if (!served) throw std::runtime_error("Could not serve the CS2 GSI endpoint");
    }

    void stop() { server_.stop(); }

private:
    ListenerOptions options_;
    httplib::Server server_;
    std::mutex run_mutex_;
    std::function<void(Json)> accept_;
};

} // namespace gsi::detail
