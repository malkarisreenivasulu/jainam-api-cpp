#include "jainam_api/client.hpp"

#include "jainam_api/auth.hpp"

#include <cpr/cpr.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>
#include <utility>

namespace {

std::string trim_bearer(std::string value) {
    constexpr auto prefix = "Bearer ";
    if (value.size() >= 7U && std::equal(prefix, prefix + 7, value.begin(),
                                        [](char left, char right) {
                                            return std::tolower(static_cast<unsigned char>(left)) ==
                                                   std::tolower(static_cast<unsigned char>(right));
                                        })) {
        value.erase(0, 7U);
    }
    return value;
}

std::string uppercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    return value;
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

std::string join_url(const std::string& base_url, const std::string& path) {
    const auto base = !base_url.empty() && base_url.back() == '/' ? base_url : base_url + '/';
    const auto offset = !path.empty() && path.front() == '/' ? 1U : 0U;
    return base + path.substr(offset);
}

}  // namespace

namespace jainam {

ApiError::ApiError(std::string message, long status_code, nlohmann::json payload)
    : std::runtime_error{std::move(message)},
      status_code_{status_code},
      payload_{std::move(payload)} {}

long ApiError::status_code() const noexcept { return status_code_; }

const nlohmann::json& ApiError::payload() const noexcept { return payload_; }

Client::Client(std::string user_session,
               std::string user_id,
               std::string base_url,
               std::chrono::milliseconds timeout)
    : user_session_{trim_bearer(std::move(user_session))},
      user_id_{std::move(user_id)},
      base_url_{std::move(base_url)},
      timeout_{timeout} {}

nlohmann::json Client::request(HttpMethod method,
                               const std::string& path,
                               std::optional<nlohmann::json> body,
                               const std::map<std::string, std::string>& query) const {
    cpr::Header headers{{"Accept", "application/json"},
                        {"Content-Type", "application/json"},
                        {"X-Source", "API"}};
    if (!user_session_.empty()) {
        headers["Authorization"] = "Bearer " + user_session_;
        headers["token"] = user_session_;
    }
    if (!user_id_.empty()) {
        headers["userId"] = user_id_;
    }

    cpr::Parameters parameters;
    for (const auto& [key, value] : query) {
        parameters.Add({key, value});
    }

    cpr::Session session;
    session.SetUrl(cpr::Url{join_url(base_url_, path)});
    session.SetHeader(std::move(headers));
    session.SetParameters(std::move(parameters));
    session.SetTimeout(cpr::Timeout{static_cast<std::int32_t>(timeout_.count())});
    if (body.has_value()) {
        session.SetBody(cpr::Body{body->dump()});
    }

    cpr::Response response;
    switch (method) {
        case HttpMethod::get:
            response = session.Get();
            break;
        case HttpMethod::post:
            response = session.Post();
            break;
        case HttpMethod::delete_:
            response = session.Delete();
            break;
    }

    if (response.error.code != cpr::ErrorCode::OK) {
        throw ApiError{"Jainam network error: " + response.error.message};
    }

    nlohmann::json payload;
    try {
        payload = nlohmann::json::parse(response.text);
    } catch (const nlohmann::json::parse_error&) {
        throw ApiError{"Jainam returned non-JSON data", response.status_code, response.text};
    }

    std::string status;
    if (payload.is_object()) {
        if (payload.contains("status") && payload["status"].is_string()) {
            status = lowercase(payload["status"].get<std::string>());
        } else if (payload.contains("stat") && payload["stat"].is_string()) {
            status = lowercase(payload["stat"].get<std::string>());
        }
    }
    const bool failed_status = status == "not_ok" || status == "error" ||
                               status == "failed" || status == "failure";
    if (response.status_code < 200L || response.status_code >= 300L || failed_status) {
        std::string message = "Jainam API request failed";
        if (payload.is_object() && payload.contains("message") && payload["message"].is_string()) {
            message = payload["message"].get<std::string>();
        } else if (payload.is_object() && payload.contains("emsg") && payload["emsg"].is_string()) {
            message = payload["emsg"].get<std::string>();
        }
        throw ApiError{message, response.status_code, payload};
    }
    return payload;
}

nlohmann::json Client::exchange_auth_code(const std::string& user_id,
                                          const std::string& auth_code,
                                          const std::string& api_secret) const {
    return request(HttpMethod::post,
                   "omt/auth/sso/vendor/getUserDetails",
                   nlohmann::json{{"userId", user_id},
                                  {"authCode", auth_code},
                                  {"checkSum", checksum(user_id, auth_code, api_secret)}});
}

nlohmann::json Client::profile() const {
    return request(HttpMethod::get, "omt/api-order-rest/v1/profile/");
}

nlohmann::json Client::funds() const {
    return request(HttpMethod::get, "omt/api-order-rest/v1/limits/");
}

nlohmann::json Client::holdings(const std::string& product) const {
    const auto normalized = lowercase(product);
    if (normalized != "cnc" && normalized != "mtf" && normalized != "mis") {
        throw std::invalid_argument{"holding product must be cnc, mtf, or mis"};
    }
    return request(HttpMethod::get, "omt/api-order-rest/v1/holdings/" + normalized);
}

nlohmann::json Client::positions() const {
    return request(HttpMethod::get, "omt/api-order-rest/v1/positions");
}

nlohmann::json Client::order_book() const {
    return request(HttpMethod::get, "omt/api-order-rest/v1/orders/book");
}

nlohmann::json Client::trade_book() const {
    return request(HttpMethod::get, "omt/api-order-rest/v1/orders/trades");
}

nlohmann::json Client::order_history(const std::string& broker_order_id) const {
    return request(HttpMethod::post,
                   "omt/api-order-rest/v1/orders/history",
                   nlohmann::json{{"brokerOrderId", broker_order_id}});
}

nlohmann::json Client::order_margin(const Order& order) const {
    return request(HttpMethod::post, "omt/od-rest-api/v1/orders/checkMargin", order.to_json());
}

nlohmann::json Client::place_order(const Order& order, bool confirmed) const {
    require_confirmation(confirmed);
    return request(HttpMethod::post,
                   "omt/api-order-rest/v1/orders/placeorder",
                   nlohmann::json::array({order.to_json()}));
}

nlohmann::json Client::modify_order(const std::string& broker_order_id,
                                    nlohmann::json changes,
                                    bool confirmed) const {
    require_confirmation(confirmed);
    if (!changes.is_object()) {
        throw std::invalid_argument{"changes must be a JSON object"};
    }
    changes["brokerOrderId"] = broker_order_id;
    return request(HttpMethod::post, "omt/api-order-rest/v1/orders/modify", changes);
}

nlohmann::json Client::cancel_order(const std::string& broker_order_id, bool confirmed) const {
    require_confirmation(confirmed);
    return request(HttpMethod::post,
                   "omt/api-order-rest/v1/orders/cancel",
                   nlohmann::json{{"brokerOrderId", broker_order_id}});
}

nlohmann::json Client::square_off(const Order& order, bool confirmed) const {
    require_confirmation(confirmed);
    return request(HttpMethod::post,
                   "omt/api-order-rest/v1/orders/positions/sqroff",
                   nlohmann::json::array({order.to_json()}));
}

nlohmann::json Client::historical_data(const std::string& token,
                                       const std::string& resolution,
                                       std::int64_t from_ms,
                                       std::int64_t to_ms,
                                       const std::string& exchange) const {
    return request(HttpMethod::post,
                   "chart/history",
                   nlohmann::json{{"token", token},
                                  {"resolution", resolution},
                                  {"from", std::to_string(from_ms)},
                                  {"to", std::to_string(to_ms)},
                                  {"exchange", uppercase(exchange)}});
}

nlohmann::json Client::create_ws_session() const {
    return request(HttpMethod::post,
                   "api/client-rest/profile/createWsSess",
                   nlohmann::json{
                       {"source", "API"}, {"userId", user_id_}, {"token", user_session_}});
}

nlohmann::json Client::invalidate_ws_session() const {
    return request(HttpMethod::post,
                   "api/client-rest/profile/invalidateWsSess",
                   nlohmann::json{
                       {"source", "API"}, {"userId", user_id_}, {"token", user_session_}});
}

nlohmann::json Client::create_order_ws_token() const {
    return request(HttpMethod::get, "odrest/ws/createWsToken");
}

std::string Client::contract_url(const std::string& exchange, const std::string& format) const {
    const auto normalized = uppercase(exchange);
    static const std::set<std::string> exchanges{
        "NSE", "NFO", "CDS", "BSE", "BFO", "BCD", "MCX", "INDICES"};
    if (exchanges.count(normalized) == 0U) {
        throw std::invalid_argument{"unsupported exchange: " + exchange};
    }
    if (lowercase(format) == "csv") {
        return join_url(base_url_, "contract/" + normalized + ".csv");
    }
    if (lowercase(format) == "json") {
        return join_url(base_url_, "contract/json/" + lowercase(normalized));
    }
    throw std::invalid_argument{"format must be csv or json"};
}

void Client::download_contracts(const std::string& exchange,
                                const std::filesystem::path& destination,
                                const std::string& format) const {
    const auto response = cpr::Get(cpr::Url{contract_url(exchange, format)},
                                   cpr::Timeout{static_cast<std::int32_t>(timeout_.count())});
    if (response.error.code != cpr::ErrorCode::OK || response.status_code < 200L ||
        response.status_code >= 300L) {
        throw ApiError{"contract download failed", response.status_code, response.text};
    }
    if (destination.has_parent_path()) {
        std::filesystem::create_directories(destination.parent_path());
    }
    std::ofstream output{destination, std::ios::binary};
    if (!output) {
        throw std::runtime_error{"cannot open contract destination: " + destination.string()};
    }
    output.write(response.text.data(), static_cast<std::streamsize>(response.text.size()));
}

const std::string& Client::user_id() const noexcept { return user_id_; }

const std::string& Client::user_session() const noexcept { return user_session_; }

void Client::require_confirmation(bool confirmed) {
    if (!confirmed) {
        throw std::logic_error{
            "live trading call blocked: pass confirmed=true after reviewing the order"};
    }
}

}  // namespace jainam
