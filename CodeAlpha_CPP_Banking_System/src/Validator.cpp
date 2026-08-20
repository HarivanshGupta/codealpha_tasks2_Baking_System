#include "Validator.h"
#include "Config.h"
#include <algorithm>
#include <cctype>
#include <sstream>

namespace Validator {

bool isNonEmpty(const std::string& text) {
    return std::any_of(text.begin(), text.end(), [](unsigned char c) {
        return !std::isspace(c);
    });
}

bool isValidName(const std::string& name) {
    if (!isNonEmpty(name)) return false;
    // Allow letters, spaces, dots and hyphens only.
    return std::all_of(name.begin(), name.end(), [](unsigned char c) {
        return std::isalpha(c) || std::isspace(c) || c == '.' || c == '-';
    });
}

bool isValidPhone(const std::string& phone) {
    if (phone.empty()) return false;
    int digitCount = 0;
    for (unsigned char c : phone) {
        if (std::isdigit(c)) {
            ++digitCount;
        } else if (c != '+' && c != '-' && c != ' ') {
            return false;
        }
    }
    return digitCount >= 7 && digitCount <= 15;
}

bool isValidAddress(const std::string& address) {
    return isNonEmpty(address);
}

bool isValidPin(const std::string& pin) {
    if (static_cast<int>(pin.size()) < BankConfig::MIN_PIN_LENGTH ||
        static_cast<int>(pin.size()) > BankConfig::MAX_PIN_LENGTH) {
        return false;
    }
    return std::all_of(pin.begin(), pin.end(), [](unsigned char c) {
        return std::isdigit(c);
    });
}

bool isValidAmountString(const std::string& text, long long& outPaise) {
    if (text.empty()) return false;

    std::string cleaned;
    for (char c : text) {
        if (c != ',') cleaned.push_back(c);
    }

    size_t dotPos = cleaned.find('.');
    std::string rupeePart = dotPos == std::string::npos ? cleaned : cleaned.substr(0, dotPos);
    std::string paisePart = dotPos == std::string::npos ? "" : cleaned.substr(dotPos + 1);

    if (rupeePart.empty()) return false;
    if (!std::all_of(rupeePart.begin(), rupeePart.end(), [](unsigned char c) { return std::isdigit(c); })) {
        return false;
    }
    if (paisePart.size() > 2) return false;
    if (!paisePart.empty() &&
        !std::all_of(paisePart.begin(), paisePart.end(), [](unsigned char c) { return std::isdigit(c); })) {
        return false;
    }
    while (paisePart.size() < 2) paisePart.push_back('0');

    try {
        long long rupees = std::stoll(rupeePart);
        long long paise = paisePart.empty() ? 0 : std::stoll(paisePart);
        outPaise = rupees * 100 + paise;
    } catch (...) {
        return false;
    }
    return outPaise > 0;
}

bool isPositiveAmount(long long amountPaise) {
    return amountPaise > 0;
}

bool parseMenuChoice(const std::string& text, int& outChoice) {
    if (text.empty()) return false;
    std::istringstream iss(text);
    int value;
    char extra;
    if (!(iss >> value)) return false;
    if (iss >> extra) return false; // trailing garbage
    outChoice = value;
    return true;
}

} // namespace Validator
