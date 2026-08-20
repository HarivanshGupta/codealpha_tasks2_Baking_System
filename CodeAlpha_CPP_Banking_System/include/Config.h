#pragma once
// Config.h
// ---------------------------------------------------------------------------
// Centralized configuration for the Secure OOP Banking Management System.
// All "magic numbers" (limits, rates, demo credentials, file paths) live
// here so they are easy to find and modify in one place.
// ---------------------------------------------------------------------------
#include <string>

namespace BankConfig {

    // --- Authentication ---
    constexpr int MAX_LOGIN_ATTEMPTS = 3;
    constexpr int LOCKOUT_MINUTES = 5;
    constexpr int MIN_PIN_LENGTH = 4;
    constexpr int MAX_PIN_LENGTH = 6;

    // --- Demo admin credentials (educational project only) ---
    constexpr const char* ADMIN_USERNAME = "admin";
    constexpr const char* ADMIN_PASSWORD = "admin123";

    // --- Banking rules ---
    // Daily withdrawal limit expressed in paise (smallest currency unit).
    // Rs. 25,000.00 => 2,500,000 paise
    constexpr long long DAILY_WITHDRAWAL_LIMIT_PAISE = 2500000LL;

    // Simple annual interest rate applied to SAVINGS accounts (4%).
    constexpr double SAVINGS_ANNUAL_INTEREST_RATE = 0.04;

    // --- Currency ---
    // "Rs." is used instead of the Rupee glyph to avoid console encoding
    // issues on some Windows terminals (see README for details).
    constexpr const char* CURRENCY_SYMBOL = "Rs.";

    // --- File paths (relative to the working directory the app is run from) ---
    constexpr const char* DATA_DIR = "data";
    constexpr const char* CUSTOMERS_FILE = "data/customers.txt";
    constexpr const char* ACCOUNTS_FILE = "data/accounts.txt";
    constexpr const char* TRANSACTIONS_FILE = "data/transactions.txt";

    // --- Helper utilities ---
    // Formats an amount stored in paise as a human readable currency string,
    // e.g. 1050050 -> "Rs. 10,500.50"
    std::string formatCurrency(long long amountPaise);

    // Returns the current date as "DD-MM-YYYY"
    std::string currentDateString();

    // Returns the current date/time as "DD-MM-YYYY HH:MM:SS"
    std::string currentDateTimeString();

} // namespace BankConfig
