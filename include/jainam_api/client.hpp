#pragma once

#include "jainam_api/order.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>

namespace jainam {

class ApiError : public std::runtime_error {
public:
    ApiError(std::string message, long status_code = 0, nlohmann::json payload = nullptr);

    [[nodiscard]] long status_code() const noexcept;
    [[nodiscard]] const nlohmann::json& payload() const noexcept;

private:
    long status_code_;
    nlohmann::json payload_;
};

enum class HttpMethod { get, post, delete_ };

class Client {
public:
    explicit Client(std::string user_session = {},
                    std::string user_id = {},
                    std::string base_url = "https://protrade.jainam.in/",
                    std::chrono::milliseconds timeout = std::chrono::seconds{20});

    [[nodiscard]] nlohmann::json request(
        HttpMethod method,
        const std::string& path,
        std::optional<nlohmann::json> body = std::nullopt,
        const std::map<std::string, std::string>& query = {}) const;

    [[nodiscard]] nlohmann::json exchange_auth_code(const std::string& user_id,
                                                    const std::string& auth_code,
                                                    const std::string& api_secret) const;

    [[nodiscard]] nlohmann::json profile() const;
    [[nodiscard]] nlohmann::json funds() const;
    [[nodiscard]] nlohmann::json holdings(const std::string& product = "cnc") const;
    [[nodiscard]] nlohmann::json positions() const;
    [[nodiscard]] nlohmann::json order_book() const;
    [[nodiscard]] nlohmann::json trade_book() const;
    [[nodiscard]] nlohmann::json order_history(const std::string& broker_order_id) const;
    [[nodiscard]] nlohmann::json order_margin(const Order& order) const;

    [[nodiscard]] nlohmann::json place_order(const Order& order, bool confirmed = false) const;
    [[nodiscard]] nlohmann::json modify_order(const std::string& broker_order_id,
                                              nlohmann::json changes,
                                              bool confirmed = false) const;
    [[nodiscard]] nlohmann::json cancel_order(const std::string& broker_order_id,
                                              bool confirmed = false) const;
    [[nodiscard]] nlohmann::json square_off(const Order& order, bool confirmed = false) const;

    [[nodiscard]] nlohmann::json historical_data(const std::string& token,
                                                 const std::string& resolution,
                                                 std::int64_t from_ms,
                                                 std::int64_t to_ms,
                                                 const std::string& exchange) const;

    [[nodiscard]] nlohmann::json create_ws_session() const;
    [[nodiscard]] nlohmann::json invalidate_ws_session() const;
    [[nodiscard]] nlohmann::json create_order_ws_token() const;

    [[nodiscard]] std::string contract_url(const std::string& exchange,
                                           const std::string& format = "csv") const;
    void download_contracts(const std::string& exchange,
                            const std::filesystem::path& destination,
                            const std::string& format = "csv") const;

    [[nodiscard]] const std::string& user_id() const noexcept;
    [[nodiscard]] const std::string& user_session() const noexcept;

private:
    static void require_confirmation(bool confirmed);

    std::string user_session_;
    std::string user_id_;
    std::string base_url_;
    std::chrono::milliseconds timeout_;
};

}  // namespace jainam
