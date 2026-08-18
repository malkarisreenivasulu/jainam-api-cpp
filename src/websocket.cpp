#include "jainam_api/websocket.hpp"

#include "jainam_api/auth.hpp"

#include <ixwebsocket/IXWebSocket.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cctype>
#include <stdexcept>
#include <thread>
#include <utility>

namespace {

std::string uppercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    return value;
}

std::string subscription_key(
    const std::vector<std::pair<std::string, std::string>>& tokens) {
    std::string result;
    for (const auto& [exchange, token] : tokens) {
        if (!result.empty()) {
            result += '#';
        }
        result += uppercase(exchange) + '|' + token;
    }
    return result;
}

}  // namespace

namespace jainam {

struct MarketTicker::Impl {
    std::string user_id;
    std::string user_session;
    MessageHandler handler;
    ix::WebSocket socket;
    std::atomic<bool> connected{false};
    std::jthread heartbeat;

    Impl(std::string id, std::string session, MessageHandler callback)
        : user_id{std::move(id)},
          user_session{std::move(session)},
          handler{std::move(callback)} {
        socket.setUrl("wss://ws.jainam.in/NorenWSTP/");
        socket.setOnMessageCallback([this](const ix::WebSocketMessagePtr& message) {
            if (message->type == ix::WebSocketMessageType::Open) {
                connected = true;
                send({{"susertoken", double_sha256(user_session)},
                      {"t", "c"},
                      {"actid", user_id + "_API"},
                      {"uid", user_id + "_API"},
                      {"source", "API"}});
                return;
            }
            if (message->type == ix::WebSocketMessageType::Close ||
                message->type == ix::WebSocketMessageType::Error) {
                connected = false;
                return;
            }
            if (message->type == ix::WebSocketMessageType::Message && handler) {
                try {
                    handler(nlohmann::json::parse(message->str));
                } catch (const nlohmann::json::parse_error&) {
                    // Ignore malformed frames; callers receive only valid JSON.
                }
            }
        });
    }

    void send(const nlohmann::json& payload) { socket.send(payload.dump()); }
};

MarketTicker::MarketTicker(std::string user_id,
                           std::string user_session,
                           MessageHandler handler)
    : impl_{std::make_unique<Impl>(std::move(user_id),
                                  std::move(user_session),
                                  std::move(handler))} {}

MarketTicker::~MarketTicker() { close(); }
MarketTicker::MarketTicker(MarketTicker&&) noexcept = default;
MarketTicker& MarketTicker::operator=(MarketTicker&&) noexcept = default;

void MarketTicker::connect() {
    if (!impl_) {
        throw std::logic_error{"ticker was moved"};
    }
    impl_->socket.start();
    impl_->heartbeat = std::jthread([impl = impl_.get()](std::stop_token stop) {
        while (!stop.stop_requested()) {
            for (int count = 0; count < 50 && !stop.stop_requested(); ++count) {
                std::this_thread::sleep_for(std::chrono::seconds{1});
            }
            if (impl->connected && !stop.stop_requested()) {
                impl->send({{"k", ""}, {"t", "h"}});
            }
        }
    });
}

void MarketTicker::close() {
    if (!impl_) {
        return;
    }
    impl_->heartbeat.request_stop();
    impl_->socket.stop();
    impl_->connected = false;
}

void MarketTicker::subscribe(
    const std::vector<std::pair<std::string, std::string>>& tokens,
    bool depth) {
    if (tokens.empty()) {
        throw std::invalid_argument{"at least one token is required"};
    }
    impl_->send({{"k", subscription_key(tokens)}, {"t", depth ? "d" : "t"}});
}

void MarketTicker::unsubscribe(
    const std::vector<std::pair<std::string, std::string>>& tokens,
    bool depth) {
    if (tokens.empty()) {
        throw std::invalid_argument{"at least one token is required"};
    }
    impl_->send({{"k", subscription_key(tokens)}, {"t", depth ? "ud" : "u"}});
}

struct OrderTicker::Impl {
    std::string user_id;
    std::string order_token;
    MessageHandler handler;
    ix::WebSocket socket;
    std::atomic<bool> connected{false};
    std::jthread heartbeat;

    Impl(std::string id, std::string token, MessageHandler callback)
        : user_id{std::move(id)},
          order_token{std::move(token)},
          handler{std::move(callback)} {
        socket.setUrl("wss://protrade.jainam.in/omo/odrest/websocket");
        socket.setOnMessageCallback([this](const ix::WebSocketMessagePtr& message) {
            if (message->type == ix::WebSocketMessageType::Open) {
                connected = true;
                send({{"orderToken", order_token}, {"userId", user_id}});
                return;
            }
            if (message->type == ix::WebSocketMessageType::Close ||
                message->type == ix::WebSocketMessageType::Error) {
                connected = false;
                return;
            }
            if (message->type == ix::WebSocketMessageType::Message && handler) {
                try {
                    handler(nlohmann::json::parse(message->str));
                } catch (const nlohmann::json::parse_error&) {
                    // Ignore malformed frames; callers receive only valid JSON.
                }
            }
        });
    }

    void send(const nlohmann::json& payload) { socket.send(payload.dump()); }
};

OrderTicker::OrderTicker(std::string user_id,
                         std::string order_token,
                         MessageHandler handler)
    : impl_{std::make_unique<Impl>(std::move(user_id),
                                  std::move(order_token),
                                  std::move(handler))} {}

OrderTicker::~OrderTicker() { close(); }
OrderTicker::OrderTicker(OrderTicker&&) noexcept = default;
OrderTicker& OrderTicker::operator=(OrderTicker&&) noexcept = default;

void OrderTicker::connect() {
    if (!impl_) {
        throw std::logic_error{"ticker was moved"};
    }
    impl_->socket.start();
    impl_->heartbeat = std::jthread([impl = impl_.get()](std::stop_token stop) {
        while (!stop.stop_requested()) {
            for (int count = 0; count < 55 && !stop.stop_requested(); ++count) {
                std::this_thread::sleep_for(std::chrono::seconds{1});
            }
            if (impl->connected && !stop.stop_requested()) {
                impl->send({{"heartbeat", "h"}, {"userId", impl->user_id}});
            }
        }
    });
}

void OrderTicker::close() {
    if (!impl_) {
        return;
    }
    impl_->heartbeat.request_stop();
    impl_->socket.stop();
    impl_->connected = false;
}

}  // namespace jainam
