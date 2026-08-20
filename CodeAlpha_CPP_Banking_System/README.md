# Secure OOP Banking Management System

**CodeAlpha C++ Programming Internship — Task 4**

A multi-file, console-based, object-oriented banking simulation written in
modern C++17. It manages customers, accounts and transactions with PIN
authentication, an admin dashboard, local file persistence, and input
validation throughout.

> **Disclaimer:** This is an **educational/demo banking application** built
> for an internship task and is **NOT production banking software**. The
> PIN "hashing," local file storage, and login-lockout logic are simplified
> for learning purposes and must never be used to protect real financial
> data. See [Authentication & Security Limitations](#authentication--security-limitations).

---

## Table of Contents

- [CodeAlpha Task 4 Requirement](#codealpha-task-4-requirement)
- [Required Features](#required-features-per-codealpha)
- [Additional Enhancements](#additional-enhancements-beyond-the-minimum-requirement)
- [Architecture](#architecture)
- [Class Responsibilities](#class-responsibilities)
- [Folder Structure](#folder-structure)
- [Technologies & C++ Concepts Demonstrated](#technologies--c-concepts-demonstrated)
- [Build Instructions](#build-instructions)
- [Run Instructions](#run-instructions)
- [Testing Instructions](#testing-instructions)
- [Data Persistence](#data-persistence)
- [Authentication & Security Limitations](#authentication--security-limitations)
- [Sample Usage & Output](#sample-usage--output)
- [Known Limitations](#known-limitations)
- [Future Improvements](#future-improvements)
- [GitHub Instructions](#github-instructions)
- [Internship Context](#internship-context)

---

## CodeAlpha Task 4 Requirement

> Design a simple banking system with the following features:
> Design classes for Customer, Account, and Transaction. Include
> appropriate attributes. Implement functions to create and manage
> customer accounts, deposits, withdrawals, and fund transfers. Provide
> a feature to display customer information, account details, and
> transaction history.

## Required Features (per CodeAlpha)

All of the following are implemented and satisfied:

- [x] `Customer`, `Account`, and `Transaction` classes with appropriate attributes
- [x] Create and manage customers and accounts
- [x] Deposits
- [x] Withdrawals
- [x] Fund transfers
- [x] Transaction history storage
- [x] View recent transactions
- [x] Display account information (balance + transaction details)

## Additional Enhancements (beyond the minimum requirement)

These are not required by CodeAlpha but were added to demonstrate more
complete C++ / software-engineering practice:

- PIN-based customer authentication with limited attempts and temporary
  account lockout
- Separate Admin login and dashboard (freeze/unfreeze accounts, search,
  system statistics)
- Account freeze / unfreeze with enforcement on all financial operations
- Configurable daily withdrawal limit (applies to withdrawals and
  outgoing transfers)
- Simple configurable savings interest calculation
- Local file persistence with a safe "write-temp-then-replace" save
  strategy to avoid corrupting data on failure
- Centralized `Config` for all limits/rates/demo credentials/paths
  (no magic numbers scattered through the code)
- Money handled internally in integer paise (smallest currency unit) to
  avoid floating-point rounding issues
- A lightweight, dependency-free automated test suite (`tests/test_main.cpp`)
- CMake build support alongside direct `g++` compilation

## Architecture

```
Customer  ──┐
Account   ──┼──►  Bank (business logic, in-memory state)
Transaction ┘        │
                      ├──► FileManager        (persistence)
                      ├──► AuthenticationManager (PIN hashing, lockouts)
                      └──► Validator          (input validation)

Admin  ──►  Bank   (admin operations delegate to Bank; kept in a
                     separate class so customer and admin workflows
                     are cleanly separated)

Config ──►  used by Bank, Validator, AuthenticationManager, main
                     (single source of truth for limits/rates/paths)

main.cpp ──►  menus, input handling, and display formatting only —
                     no banking business rules live here
```

## Class Responsibilities

| Class / Module           | Responsibility |
|---------------------------|----------------|
| `Customer`                | Customer identity, contact details, linked account numbers |
| `Account`                 | Balance, type, status, PIN hash, daily withdrawal tracking |
| `Transaction`              | Immutable record of a single financial event |
| `Bank`                     | All business rules: create customer/account, deposit, withdraw, transfer, interest, freeze/unfreeze, statistics, transaction queries |
| `Admin`                    | Admin login/session and delegation of admin-only operations to `Bank` |
| `FileManager`               | Loads/saves customers, accounts and transactions to local text files safely |
| `Validator`                 | Stateless reusable input-validation helpers |
| `AuthenticationManager`      | PIN hashing/verification and login attempt/lockout tracking |
| `Config`                    | Centralized constants (limits, rates, demo credentials, file paths) and currency/date formatting helpers |
| `main.cpp`                   | Console menus, input loops, and display formatting |

## Folder Structure

```
CodeAlpha_CPP_Banking_System/
├── include/                 # Header files (class declarations)
│   ├── Customer.h
│   ├── Account.h
│   ├── Transaction.h
│   ├── Bank.h
│   ├── Admin.h
│   ├── FileManager.h
│   ├── Validator.h
│   ├── AuthenticationManager.h
│   └── Config.h
├── src/                      # Implementation files
│   ├── main.cpp
│   ├── Customer.cpp
│   ├── Account.cpp
│   ├── Transaction.cpp
│   ├── Bank.cpp
│   ├── Admin.cpp
│   ├── FileManager.cpp
│   ├── Validator.cpp
│   ├── AuthenticationManager.cpp
│   └── Config.cpp
├── tests/
│   ├── test_main.cpp         # Lightweight automated test suite
│   └── README.md
├── data/                      # Local persistence (generated at runtime)
│   └── .gitkeep
├── README.md
├── .gitignore
└── CMakeLists.txt
```

## Technologies & C++ Concepts Demonstrated

- C++17, STL containers (`std::vector`, `std::map`)
- Classes, encapsulation (private data + accessors), and enum classes
  (`AccountType`, `AccountStatus`, `TransactionType`, `TransactionStatus`,
  `CustomerStatus`)
- `const` correctness and reference parameters
- File I/O with a safe temp-file write strategy
- `std::chrono` / `<ctime>` for timestamps
- `iomanip` / `stringstream` for formatted currency and table output
- Exception-safe parsing (no crashes on malformed input or corrupted
  data records)
- Integer-based money representation (paise) instead of floating point
- No raw owning pointers, no global mutable state, no third-party
  dependencies

## Build Instructions

### Option A — Direct g++ (VS Code terminal, no CMake needed)

```bash
g++ -std=c++17 -Iinclude src/*.cpp -o banking_system
```

Windows (MinGW/GCC), same command works in the VS Code terminal:

```powershell
g++ -std=c++17 -Iinclude src/*.cpp -o banking_system.exe
```

### Option B — CMake

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

This produces two executables: `banking_system` (the application) and
`banking_tests` (the test suite).

## Run Instructions

```bash
./banking_system         # Linux / macOS
.\banking_system.exe      # Windows
```

Run the program from the project root (or anywhere with write access) so
the `data/` folder can be created/used for persistence.

## Testing Instructions

```bash
g++ -std=c++17 -Iinclude src/Config.cpp src/Customer.cpp src/Account.cpp src/Transaction.cpp src/Validator.cpp src/AuthenticationManager.cpp src/FileManager.cpp src/Bank.cpp src/Admin.cpp tests/test_main.cpp -o banking_tests
./banking_tests
```

Or, after a CMake build: `./banking_tests` (or `banking_tests.exe`).

This project was compiled and the full test suite was run during
development: **all 45 checks passed** (`g++ 13`, C++17, Linux). See
`tests/README.md` for exactly what is covered.

## Data Persistence

Data is stored locally as pipe-delimited (`|`) text files, one record per
line, so it stays easy to read and understand as an intern:

- `data/customers.txt` — `customerId|name|phone|address|status|accountNumbers(comma-separated)`
- `data/accounts.txt` — `accountNumber|customerId|type|balancePaise|status|pinHash|dailyWithdrawnPaise|lastWithdrawalDate|transactionIds(comma-separated)`
- `data/transactions.txt` — `id|type|accountNumber|relatedAccountNumber|amountPaise|timestamp|status|description`

Balances and amounts are stored as integer **paise** (1 rupee = 100 paise)
to avoid floating-point rounding problems with money.

Saves use a **write-to-temporary-file-then-replace** strategy
(`FileManager::safeWriteLines`), so an interrupted or failed write never
leaves the original data file half-written or corrupted. Missing files are
treated as an empty data set rather than an error, and individual
corrupted lines are skipped with a `[WARNING]` instead of crashing the
whole load.

## Authentication & Security Limitations

- PINs are never stored as plain text; they go through
  `AuthenticationManager::hashPin`, which combines the account number as a
  salt with `std::hash<std::string>`. **This is a simple, standard-library
  based obfuscation mechanism, not a cryptographic hash** (unlike
  bcrypt/argon2/PBKDF2 used in real systems), and it is not collision- or
  attack-resistant.
- Login attempts are limited (`BankConfig::MAX_LOGIN_ATTEMPTS`, default 3);
  exceeding the limit temporarily locks the account for
  `BankConfig::LOCKOUT_MINUTES` (default 5 minutes).
- Admin credentials are a hard-coded **demo** username/password
  (`admin` / `admin123`) defined in `Config.h`, clearly for local testing
  only — never use real credentials here.
- There is no encryption of data at rest, no network transport, and no
  protection against someone with direct file-system access. This project
  demonstrates authentication *concepts*, not production security.

## Sample Usage & Output

```
========================================
        SECURE BANKING SYSTEM
========================================
1. Register Customer
2. Create Account
3. Customer Login
4. Admin Login
5. Exit
========================================
Choice: 3

--- Customer Login ---
Account Number: 10000001
PIN: ****
[SUCCESS] Login successful.
========================================
          CUSTOMER MENU
========================================
1. Account Information
2. Check Balance
...
```

Sample account statement:

```
========================================
           ACCOUNT STATEMENT
========================================

Account Holder : Aditi Sharma
Account Number : 10000001
Account Type   : SAVINGS

Opening Balance : Rs. 0.00

Date        Type          Amount
19-08-2026  DEPOSIT       +Rs. 10,000.00
19-08-2026  TRANSFER      -Rs. 300.00

Current Balance : Rs. 9,700.00
========================================
```

(Currency is displayed as `Rs.` rather than the `₹` glyph to avoid
character-encoding issues in some Windows console fonts/code pages.)

## Known Limitations

- Single-user console session (no concurrent multi-user access/locking)
- No encryption of persisted data files
- Interest application is a simplified, manually-triggered demo
  calculation, not a real bank's accrual engine
- No unit-test framework dependency — tests are hand-rolled and simple
  by design

## Future Improvements

- Optional AES-based encryption for local data files
- More granular transaction filtering (by date range, by type, in the UI)
- A proper cryptographic PIN hash (e.g., PBKDF2) if this were to ever
  handle anything beyond demo data
- Scheduled/automatic interest accrual instead of a manual menu action

## GitHub Instructions

```bash
git init
git add .
git commit -m "CodeAlpha Task 4: Secure OOP Banking Management System"
git branch -M main
git remote add origin <your-repo-url>
git push -u origin main
```

`.gitignore` already excludes build artifacts (`build/`, `*.exe`,
`banking_system`, `banking_tests`), runtime data files
(`data/*.txt`, keeping only `data/.gitkeep`), and common editor/OS files.

Recommended repository name: `CodeAlpha_CPP_Banking_System`.

## Internship Context

This project was built to satisfy **Task 4 (Banking System)** of the
CodeAlpha C++ Programming Internship. It is a standalone deliverable and
does not include or modify any other internship task (e.g., Task 1's
CGPA Calculator).
