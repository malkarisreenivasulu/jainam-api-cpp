#include "jainam_api/jainam_api.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error{message};
    }
}

}  // namespace

int main() {
    try {
        require(jainam::login_url("abc") == "https://protrade.jainam.in/?appcode=abc",
                "login URL mismatch");
        require(jainam::checksum("user", "auth", "secret") ==
                    "76ec8d8a52d27c868f6d89d95b7266062a4f49c9b03fa16af67bb01aeb9b0797",
                "checksum mismatch");

        const jainam::Order order{
            .exchange = "nse",
            .instrument_id = "14366",
            .transaction_type = "buy",
            .quantity = 1,
            .product = "longterm",
            .price = "6.30",
        };
        const auto payload = order.to_json();
        require(payload.at("exchange") == "NSE", "exchange was not normalized");
        require(payload.at("instrumentId") == "14366", "instrument field mismatch");
        require(payload.at("transactionType") == "BUY", "side was not normalized");

        const jainam::Client client{"fake-session", "fake-user"};
        bool blocked = false;
        try {
            static_cast<void>(client.cancel_order("fake-order"));
        } catch (const std::logic_error&) {
            blocked = true;
        }
        require(blocked, "live cancellation was not blocked");

        std::cout << "All Jainam API C++ tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
