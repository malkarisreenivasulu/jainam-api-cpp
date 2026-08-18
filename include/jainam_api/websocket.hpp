#pragma once

#include <nlohmann/json.hpp>

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace jainam {

using MessageHandler = std::function<void(const nlohmann::json&)>;

class MarketTicker {
public:
    MarketTicker(std::string user_id,
                 std::string user_session,
                 MessageHandler handler);
    ~MarketTicker();

    MarketTicker(const MarketTicker&) = delete;
    MarketTicker& operator=(const MarketTicker&) = delete;
    MarketTicker(MarketTicker&&) noexcept;
    MarketTicker& operator=(MarketTicker&&) noexcept;

    void connect();
    void close();
    void subscribe(const std::vector<std::pair<std::string, std::string>>& tokens,
                   bool depth = false);
    void unsubscribe(const std::vector<std::pair<std::string, std::string>>& tokens,
                     bool depth = false);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class OrderTicker {
public:
    OrderTicker(std::string user_id,
                std::string order_token,
                MessageHandler handler);
    ~OrderTicker();

    OrderTicker(const OrderTicker&) = delete;
    OrderTicker& operator=(const OrderTicker&) = delete;
    OrderTicker(OrderTicker&&) noexcept;
    OrderTicker& operator=(OrderTicker&&) noexcept;

    void connect();
    void close();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace jainam
