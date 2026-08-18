# Jainam API C++

[![CI](https://github.com/malkarisreenivasulu/jainam-api-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/malkarisreenivasulu/jainam-api-cpp/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/malkarisreenivasulu/jainam-api-cpp)](https://github.com/malkarisreenivasulu/jainam-api-cpp/releases)
[![License](https://img.shields.io/github/license/malkarisreenivasulu/jainam-api-cpp)](LICENSE)

**Developed by Sreenivasulu Malkari.**

Jainam API C++ is a modern C++20 client library for the Jainam ProTrade API. It provides authentication helpers, portfolio and order APIs, historical data, contract downloads, market-data WebSockets, and order-update WebSockets in one reusable package.

> Trading involves financial risk. Test carefully, verify every instrument and price, and begin with the smallest practical quantity. You are responsible for every request sent with your credentials.

## What is included

- Browser login URL and authentication checksum helpers
- Profile, funds, holdings, positions, orders, trades, and order history
- Margin checks and historical candles
- Place, modify, cancel, and square-off operations
- Explicit confirmation required for every live trading call
- CSV and JSON contract-master helpers
- Market-feed and order-update WebSocket clients
- JSON responses through `nlohmann::json`
- CMake integration, examples, tests, and GitHub Actions

## Requirements

- A Jainam account with API access
- A C++20 compiler (GCC 11+, Clang 14+, or Apple Clang 14+ recommended)
- CMake 3.20 or newer
- Git and an internet connection during the first CMake configure

## Step 1: Open a Jainam account if needed

These are referral links from Sreenivasulu Malkari:

- [Premium account](https://jplus.jainam.in/refer/feSFm58qRQBC)
- [DIY account](https://jplus.jainam.in/refer/aPY9Y2QeHnTy)

Using a referral link may benefit the referrer. Account approval, charges, API access, and trading services are governed by Jainam's current terms.

## Step 2: Get API credentials

Sign in to Jainam ProTrade, enable API access, and keep these values ready:

- app code
- API secret
- user ID
- the short-lived authorization code returned by the login flow

Never commit secrets or session tokens to GitHub.

## Step 3: Add Jainam API C++ to your project

The simplest approach is CMake `FetchContent`:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_trading_app LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    jainam_api_cpp
    GIT_REPOSITORY https://github.com/malkarisreenivasulu/jainam-api-cpp.git
    GIT_TAG v0.1.0
)
set(JAINAM_API_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JAINAM_API_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(jainam_api_cpp)

add_executable(my_trading_app main.cpp)
target_link_libraries(my_trading_app PRIVATE JainamAPI::jainam_api)
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build --parallel
```

## Step 4: Create a login URL and session

```cpp
#include <jainam_api/jainam_api.hpp>
#include <iostream>

int main() {
    const std::string app_code = "YOUR_APP_CODE";
    std::cout << "Open this URL: " << jainam::login_url(app_code) << '\n';

    // After login, copy the returned authorization code.
    const jainam::Client auth_client;
    const auto result = auth_client.exchange_auth_code(
        "YOUR_USER_ID", "RETURNED_AUTH_CODE", "YOUR_API_SECRET");

    // Inspect the response and store the returned session securely.
    std::cout << result.dump(2) << '\n';
}
```

Authorization codes and sessions expire. Generate a new one when Jainam requires it.

## Step 5: Read account data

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
    std::cout << api.positions().dump(2) << '\n';
}
```

Set credentials in your terminal before running the program:

```bash
export JAINAM_USER_ID="your_user_id"
export JAINAM_USER_SESSION="your_user_session"
./build/my_trading_app
```

## Step 6: Check and place an order

Always get the current instrument ID from the latest contract master. The following values are placeholders and must be replaced.

```cpp
jainam::Order order{
    .exchange = "NSE",
    .instrument_id = "VERIFY_FROM_TODAYS_CONTRACT",
    .transaction_type = "BUY",
    .quantity = 1,
    .product = "LONGTERM",
    .order_type = "LIMIT",
    .price = "VERIFY_CURRENT_PRICE",
    .order_tag = "my-first-cpp-order",
};

const auto margin = api.order_margin(order);       // read-only check
const auto result = api.place_order(order, true);  // sends a live order
```

Live calls are blocked unless `true` is passed as the final confirmation argument. This guard applies to place, modify, cancel, and square-off operations.

## WebSocket market data

Create a WebSocket session with `api.create_ws_session()` before connecting. Subscribe only with valid exchange and token pairs from the current contract master.

```cpp
jainam::MarketTicker ticker{
    api.user_id(),
    api.user_session(),
    [](const nlohmann::json& message) {
        std::cout << message.dump() << '\n';
    }
};

ticker.connect();
ticker.subscribe({{"NSE", "VALID_TOKEN"}});
```

Keep the process alive for as long as quotes are required, then call `ticker.close()`.

## Build this repository

```bash
git clone https://github.com/malkarisreenivasulu/jainam-api-cpp.git
cd jainam-api-cpp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The first configure downloads pinned open-source C++ dependencies. See [Getting Started](docs/GETTING_STARTED.md), [API Reference](docs/API_REFERENCE.md), and the complete [C++ blog article](BLOG_JAINAM_API_CPP.md).

## Security

Use environment variables or a secret manager. Do not hard-code app secrets, sessions, or personal account data. See [SECURITY.md](SECURITY.md) for reporting security issues.

## Contributing

Bug reports, documentation improvements, tests, and focused pull requests are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) before contributing.

## License

Released under the [MIT License](LICENSE).

**Jainam API C++ — Developed by Sreenivasulu Malkari.**
