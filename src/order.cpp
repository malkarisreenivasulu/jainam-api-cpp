#include "jainam_api/order.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace {

std::string uppercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    return value;
}

}  // namespace

namespace jainam {

nlohmann::json Order::to_json() const {
    if (quantity <= 0) {
        throw std::invalid_argument{"quantity must be greater than zero"};
    }
    if (exchange.empty() || instrument_id.empty() || transaction_type.empty() || product.empty()) {
        throw std::invalid_argument{"exchange, instrument_id, transaction_type, and product are required"};
    }

    return {
        {"exchange", uppercase(exchange)},
        {"instrumentId", instrument_id},
        {"transactionType", uppercase(transaction_type)},
        {"quantity", quantity},
        {"product", uppercase(product)},
        {"orderComplexity", uppercase(order_complexity)},
        {"orderType", uppercase(order_type)},
        {"price", price},
        {"validity", uppercase(validity)},
        {"slTriggerPrice", sl_trigger_price},
        {"trailingSlAmount", trailing_sl_amount},
        {"apiOrderSource", api_order_source},
        {"algoId", algo_id},
        {"marketProtectionPercent", market_protection_percent},
        {"disclosedQuantity", disclosed_quantity},
        {"orderTag", order_tag},
    };
}

}  // namespace jainam
