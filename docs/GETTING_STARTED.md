# Getting Started with Jainam API C++

**Developed by Sreenivasulu Malkari.**

This guide takes you from an empty folder to your first authenticated Jainam API request.

## 1. Install the tools

Install Git, CMake 3.20+, and a C++20 compiler. Confirm that they work:

```bash
git --version
cmake --version
c++ --version
```

On macOS, install Apple's Command Line Tools with `xcode-select --install`. On Ubuntu, install `build-essential`, `cmake`, `git`, and `libssl-dev` through APT.

## 2. Download and test the library

```bash
git clone https://github.com/malkarisreenivasulu/jainam-api-cpp.git
cd jainam-api-cpp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The first configuration takes longer because CMake downloads the pinned JSON, HTTP, and WebSocket dependencies.

## 3. Create a small application

Create `main.cpp`:

```cpp
#include <jainam_api/jainam_api.hpp>

#include <cstdlib>
#include <iostream>
#include <stdexcept>

int main() {
    const char* session = std::getenv("JAINAM_USER_SESSION");
    const char* user_id = std::getenv("JAINAM_USER_ID");
    if (session == nullptr || user_id == nullptr) {
        throw std::runtime_error("Set JAINAM_USER_SESSION and JAINAM_USER_ID");
    }

    try {
        const jainam::Client api{session, user_id};
        std::cout << api.profile().dump(2) << '\n';
    } catch (const jainam::ApiError& error) {
        std::cerr << "API error: " << error.what()
                  << " (HTTP " << error.status_code() << ")\n";
        return 1;
    }
}
```

Copy the `FetchContent` example from the main README into `CMakeLists.txt`, then build and run it.

## 4. Understand authentication

1. Generate the browser URL with `jainam::login_url(app_code)`.
2. Open the URL and complete the Jainam login flow.
3. Read the returned authorization code from the redirect.
4. Call `exchange_auth_code(user_id, auth_code, api_secret)`.
5. Store the returned session in a secure secret store or environment variable.

The library computes the required SHA-256 checksum for step 4. Do not print credentials or upload `.env` files.

## 5. Learn without placing an order

Start with read-only methods such as `profile()`, `funds()`, `holdings()`, `positions()`, and `order_book()`. You can construct an `Order` and print `order.to_json()` without sending it.

Live methods require an explicit `true` confirmation. Review the instrument, exchange, side, product, order type, quantity, price, and current market state before enabling it.

## 6. Use current contract data

```cpp
api.download_contracts("NSE", "data/NSE.csv");
```

Contract identifiers can change. Download current data and do not copy an instrument ID blindly from an old example.

## Common problems

- **CMake is too old:** install CMake 3.20 or newer.
- **Dependency download fails:** verify Git and internet access, then configure again.
- **401 or 403 response:** create a fresh session and confirm the user ID.
- **Order rejected:** inspect `ApiError::payload()` and verify the order fields against the current Jainam API documentation.
- **No WebSocket ticks:** create a WebSocket session, verify the token, and keep the process alive.

For available methods, continue to [API Reference](API_REFERENCE.md).
