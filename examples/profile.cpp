#include "jainam_api/jainam_api.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

int main() {
    const auto* session = std::getenv("JAINAM_USER_SESSION");
    const auto* user_id = std::getenv("JAINAM_USER_ID");
    if (session == nullptr || user_id == nullptr) {
        throw std::runtime_error{"Set JAINAM_USER_SESSION and JAINAM_USER_ID"};
    }

    const jainam::Client api{session, user_id};
    std::cout << api.profile().dump(2) << '\n';
    std::cout << api.funds().dump(2) << '\n';
}
