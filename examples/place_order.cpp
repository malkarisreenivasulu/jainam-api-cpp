#include "jainam_api/jainam_api.hpp"

#include <iostream>

int main() {
    const jainam::Order order{
        .exchange = "NSE",
        .instrument_id = "VERIFY_FROM_TODAYS_CONTRACT",
        .transaction_type = "BUY",
        .quantity = 1,
        .product = "LONGTERM",
        .order_type = "LIMIT",
        .price = "VERIFY_CURRENT_PRICE",
        .order_tag = "jainam-api-cpp-example",
    };

    std::cout << order.to_json().dump(2) << '\n';

    // A real order requires credentials plus an explicit confirmation:
    // const jainam::Client api{session, user_id};
    // std::cout << api.place_order(order, true).dump(2) << '\n';
}
