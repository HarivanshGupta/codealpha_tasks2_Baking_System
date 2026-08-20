#include "Config.h"
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <algorithm>

namespace BankConfig {

std::string formatCurrency(long long amountPaise) {
    bool negative = amountPaise < 0;
    unsigned long long v = negative ? static_cast<unsigned long long>(-amountPaise)
                                     : static_cast<unsigned long long>(amountPaise);

    unsigned long long rupees = v / 100;
    unsigned long long paise = v % 100;

    // Insert thousands separators into the rupee portion.
    std::string digits = std::to_string(rupees);
    std::string grouped;
    int count = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        grouped.push_back(*it);
        ++count;
        if (count == 3 && (digits.rend() - it - 1) != 0) {
            grouped.push_back(',');
        } else if (count > 3 && (count - 3) % 2 == 0 && (digits.rend() - it - 1) != 0) {
            grouped.push_back(',');
        }
    }
    std::reverse(grouped.begin(), grouped.end());

    std::ostringstream oss;
    if (negative) oss << "-";
    oss << CURRENCY_SYMBOL << " " << grouped << "."
        << std::setw(2) << std::setfill('0') << paise;
    return oss.str();
}

std::string currentDateString() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmVal{};
#if defined(_WIN32)
    localtime_s(&tmVal, &t);
#else
    localtime_r(&t, &tmVal);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmVal, "%d-%m-%Y");
    return oss.str();
}

std::string currentDateTimeString() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmVal{};
#if defined(_WIN32)
    localtime_s(&tmVal, &t);
#else
    localtime_r(&t, &tmVal);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmVal, "%d-%m-%Y %H:%M:%S");
    return oss.str();
}

} // namespace BankConfig
