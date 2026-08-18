# Jainam API C++: Build Fast Trading Integrations with Modern C++

**Developed by Sreenivasulu Malkari.**

Algorithmic trading developers often choose C++ when predictable performance, efficient memory use, and direct control over long-running market-data connections matter. The missing piece is usually a reusable client that turns broker API calls into a clean, understandable C++ interface.

I developed and open-sourced **Jainam API C++** to provide that foundation:

**GitHub:** [https://github.com/malkarisreenivasulu/jainam-api-cpp](https://github.com/malkarisreenivasulu/jainam-api-cpp)

The project packages Jainam ProTrade authentication, portfolio information, orders, historical data, contract files, and WebSockets into a modern C++20 library. It is designed for students learning API integration, individual algo traders building their first tool, and experienced C++ developers who want a reusable starting point.

## Why Jainam API C++?

A broker integration has several moving parts: generating the login URL, calculating the authentication checksum, attaching session headers, constructing exact JSON payloads, handling API failures, maintaining WebSocket heartbeats, and preventing accidental live requests during development.

Jainam API C++ brings those responsibilities together. Applications can focus on strategy and risk controls while the library handles transport and common request structure.

The first release includes:

- authentication and session helpers;
- profile, funds, holdings, and positions;
- order book, trade book, and order history;
- margin checks and historical candles;
- place, modify, cancel, and square-off operations;
- contract-master downloads;
- market-data and order-update WebSockets;
- typed errors, tests, examples, and CI.

Live trading methods also require an explicit confirmation argument. This does not replace proper risk management, but it helps prevent a development call from becoming a real order merely because credentials are present.

## Installation with CMake

Jainam API C++ uses CMake and pins its open-source dependencies. Add it to an existing project with `FetchContent`:

```cmake
include(FetchContent)
FetchContent_Declare(
    jainam_api_cpp
    GIT_REPOSITORY https://github.com/malkarisreenivasulu/jainam-api-cpp.git
    GIT_TAG v0.1.0
)
set(JAINAM_API_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JAINAM_API_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(jainam_api_cpp)

target_link_libraries(your_app PRIVATE JainamAPI::jainam_api)
```

You need CMake 3.20 or newer and a C++20 compiler. During the first configuration, CMake downloads the pinned HTTP, JSON, and WebSocket libraries.

## Your first account request

Store the user ID and session securely, then construct a client:

```cpp
#include <jainam_api/jainam_api.hpp>
#include <cstdlib>
#include <iostream>

int main() {
    const jainam::Client api{
        std::getenv("JAINAM_USER_SESSION"),
        std::getenv("JAINAM_USER_ID")
    };

    std::cout << api.profile().dump(2) << '\n';
    std::cout << api.funds().dump(2) << '\n';
}
```

Responses use `nlohmann::json`, making it easy to inspect the raw broker response and extract only the fields an application needs. API failures throw `jainam::ApiError`, which contains the HTTP status and response payload for diagnosis.

## Authentication flow

Generate the browser login URL using `jainam::login_url(app_code)`. After completing login and receiving an authorization code, call:

```cpp
const jainam::Client auth_client;
const auto session_response = auth_client.exchange_auth_code(
    user_id,
    authorization_code,
    api_secret
);
```

The library generates the required SHA-256 checksum. Credentials and returned sessions must never be committed to a repository, copied into screenshots, or printed in production logs.

## Constructing an order safely

An order is represented by `jainam::Order`:

```cpp
jainam::Order order{
    .exchange = "NSE",
    .instrument_id = "VERIFY_FROM_CURRENT_CONTRACT",
    .transaction_type = "BUY",
    .quantity = 1,
    .product = "LONGTERM",
    .order_type = "LIMIT",
    .price = "VERIFY_CURRENT_PRICE",
    .order_tag = "cpp-strategy",
};

std::cout << order.to_json().dump(2) << '\n';
const auto margin = api.order_margin(order);
```

This code only prepares and checks the order. A live request needs `api.place_order(order, true)`. Before enabling it, confirm the current instrument contract, side, product, quantity, limit price, available funds, exchange status, and maximum acceptable loss.

## Streaming market data

The `MarketTicker` class owns its WebSocket connection, sends heartbeat messages, and converts valid frames into JSON callbacks:

```cpp
jainam::MarketTicker ticker{
    api.user_id(),
    api.user_session(),
    [](const nlohmann::json& tick) {
        std::cout << tick.dump() << '\n';
    }
};

ticker.connect();
ticker.subscribe({{"NSE", "VALID_TOKEN"}});
```

The project also includes `OrderTicker` for order updates. A production program should add its own reconnection policy, observability, persistent audit trail, position reconciliation, and risk limits around these building blocks.

## Who can use this project?

Students can use the examples to understand REST authentication, JSON, CMake, and WebSockets. Algo traders can build scanners, dashboards, research utilities, and execution services. Experienced programmers can extend the generic request method when a new documented endpoint appears.

The repository is released under the MIT License. Contributions are welcome when they include focused code, tests, documentation, and no personal credentials or account data.

## Need a Jainam account?

You may use one of my referral links:

- [Jainam Premium account](https://jplus.jainam.in/refer/feSFm58qRQBC)
- [Jainam DIY account](https://jplus.jainam.in/refer/aPY9Y2QeHnTy)

Using these links may benefit me as the referrer. Review the current account terms, charges, and eligibility before opening an account.

## Start building

Clone the source, run the tests, and begin with read-only endpoints:

```bash
git clone https://github.com/malkarisreenivasulu/jainam-api-cpp.git
cd jainam-api-cpp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Read the beginner guide and API reference inside the repository, then adapt the examples to your own controlled environment.

**Jainam API C++ — Developed by Sreenivasulu Malkari.**

Trading and investing involve risk. This software is provided as a development tool, not financial advice. Test thoroughly and independently verify every request before using real funds.
