# Tests

This project uses a small, dependency-free test runner instead of a full
testing framework (kept intentionally lightweight for an internship-scope
console project).

## What is covered

`test_main.cpp` exercises:

- Customer creation and duplicate-ID rejection
- Account creation (SAVINGS and CURRENT) and unique account numbers
- Deposit, including zero/negative amount rejection
- Withdrawal, including insufficient-balance rejection
- Frozen-account operation blocking
- Fund transfer, including invalid destination, self-transfer, and
  atomicity on failure (balances unchanged if a transfer fails)
- Transaction creation and per-account transaction history
- Daily withdrawal limit enforcement
- Login success, login failure, and account lockout after repeated
  failed PIN attempts
- Freeze / unfreeze account
- Savings interest (applies to SAVINGS, rejected for CURRENT)
- Admin login (correct and incorrect credentials)
- Core `Validator` rules
- Persistence: save to disk, reload into a fresh `Bank` instance, and
  confirm customer/account data round-trips correctly

## Build & run

From the project root:

```
g++ -std=c++17 -Iinclude src/Config.cpp src/Customer.cpp src/Account.cpp src/Transaction.cpp src/Validator.cpp src/AuthenticationManager.cpp src/FileManager.cpp src/Bank.cpp src/Admin.cpp tests/test_main.cpp -o banking_tests
./banking_tests
```

Or, if you built with CMake, the `banking_tests` target is produced
alongside `banking_system` automatically:

```
mkdir build && cd build
cmake ..
cmake --build .
./banking_tests        # or banking_tests.exe on Windows
```

The test runner prints `[PASS]` / `[FAIL]` for each check and exits with a
non-zero status code if any check failed, so it can be wired into a CI
pipeline later if desired.

Note: the persistence test writes to the real `data/` directory relative to
the working directory the tests are run from (the same files the main
application uses). Run the tests from the project root, or from a `build/`
directory that has its own `data/` folder, to avoid mixing test data with
data from manual runs of `banking_system`.
