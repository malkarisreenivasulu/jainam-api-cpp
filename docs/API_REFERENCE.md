# Jainam API C++ Reference

**Developed by Sreenivasulu Malkari.**

Include the complete public API with:

```cpp
#include <jainam_api/jainam_api.hpp>
```

All API responses are returned as `nlohmann::json` so applications can access fields without a second parser.

## Authentication helpers

| Function | Purpose |
|---|---|
| `login_url(app_code)` | Build the browser authorization URL |
| `checksum(user_id, auth_code, api_secret)` | Calculate the authentication checksum |
| `double_sha256(value)` | Calculate the market WebSocket session hash |
| `Client::exchange_auth_code(...)` | Exchange an authorization code for user details/session data |

## Account and portfolio

| Method | Purpose |
|---|---|
| `profile()` | Read the user profile |
| `funds()` | Read available limits and balances |
| `holdings(product)` | Read `cnc`, `mtf`, or `mis` holdings |
| `positions()` | Read current positions |

## Orders and trades

| Method | Purpose | Live confirmation |
|---|---|---|
| `order_book()` | Read all orders | No |
| `trade_book()` | Read completed trades | No |
| `order_history(broker_order_id)` | Read one order's history | No |
| `order_margin(order)` | Estimate/check margin | No |
| `place_order(order, confirmed)` | Submit an order | `confirmed=true` |
| `modify_order(id, changes, confirmed)` | Modify an order | `confirmed=true` |
| `cancel_order(id, confirmed)` | Cancel an order | `confirmed=true` |
| `square_off(order, confirmed)` | Submit a square-off request | `confirmed=true` |

`Order::to_json()` validates required fields and converts common categorical values to uppercase. API-side business validation still applies.

## Market data and contracts

| Method | Purpose |
|---|---|
| `historical_data(token, resolution, from_ms, to_ms, exchange)` | Request historical candles using Unix milliseconds |
| `contract_url(exchange, format)` | Build a CSV or JSON contract-master URL |
| `download_contracts(exchange, destination, format)` | Download a contract master |

Supported contract exchanges are NSE, NFO, CDS, BSE, BFO, BCD, MCX, and INDICES.

## WebSockets

Use `create_ws_session()` and `invalidate_ws_session()` to manage the market-data session. `MarketTicker` accepts `(exchange, token)` pairs and supports quote or depth subscriptions.

Use `create_order_ws_token()` to request the token needed by `OrderTicker`. Both ticker classes invoke a callback for each valid JSON message and manage heartbeat messages internally.

## Generic requests

`Client::request()` is public so newly introduced Jainam endpoints can be used before a named convenience method is added:

```cpp
const auto response = api.request(
    jainam::HttpMethod::get,
    "path/from/the/Jainam/documentation",
    std::nullopt,
    {{"key", "value"}}
);
```

Use the generic method only with documented endpoints and validated input.

## Error handling

Network errors, non-JSON responses, non-2xx responses, and API failure statuses throw `jainam::ApiError`.

```cpp
try {
    const auto profile = api.profile();
} catch (const jainam::ApiError& error) {
    std::cerr << error.what() << '\n';
    std::cerr << "HTTP status: " << error.status_code() << '\n';
    std::cerr << error.payload().dump(2) << '\n';
}
```

Local input problems throw standard exceptions such as `std::invalid_argument` or `std::logic_error`.
