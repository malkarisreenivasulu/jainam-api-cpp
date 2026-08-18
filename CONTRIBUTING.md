# Contributing to Jainam API C++

**Developed by Sreenivasulu Malkari.** Contributions are welcome.

## Development workflow

1. Fork the repository and create a focused branch.
2. Make the smallest complete change.
3. Add or update tests and documentation.
4. Build with warnings enabled and run the test suite.
5. Open a pull request explaining the behavior and verification.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Use C++20, RAII, clear ownership, and the existing naming style. Do not include credentials, session values, account data, or real order identifiers in tests and examples. New live trading methods must retain an explicit confirmation guard.

By contributing, you agree that your contribution will be licensed under the MIT License.
