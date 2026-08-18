#pragma once

#include <nlohmann/json.hpp>

#include <string>

namespace jainam {

struct Order {
    std::string exchange;
    std::string instrument_id;
    std::string transaction_type;
    int quantity{0};
    std::string product;
    std::string order_type{"LIMIT"};
    std::string order_complexity{"REGULAR"};
    nlohmann::json price{""};
    std::string validity{"DAY"};
    nlohmann::json sl_trigger_price{""};
    nlohmann::json trailing_sl_amount{""};
    std::string api_order_source{"API"};
    std::string algo_id;
    nlohmann::json market_protection_percent{""};
    nlohmann::json disclosed_quantity{""};
    std::string order_tag;

    /// Validate and convert this order to Jainam's JSON field names.
    [[nodiscard]] nlohmann::json to_json() const;
};

}  // namespace jainam
