#pragma once
// Validator.h
// ---------------------------------------------------------------------------
// Reusable, stateless input-validation utilities shared across the app so
// validation rules are not duplicated in every menu handler.
// ---------------------------------------------------------------------------
#include <string>

namespace Validator {

    bool isNonEmpty(const std::string& text);
    bool isValidName(const std::string& name);
    bool isValidPhone(const std::string& phone);
    bool isValidAddress(const std::string& address);

    // PIN must be numeric and within the configured length range.
    bool isValidPin(const std::string& pin);

    // Amount strings must parse to a positive value with at most 2 decimals.
    bool isValidAmountString(const std::string& text, long long& outPaise);

    bool isPositiveAmount(long long amountPaise);

    // Generic numeric-menu-choice parser; returns false on bad input
    // instead of throwing or crashing.
    bool parseMenuChoice(const std::string& text, int& outChoice);
}
