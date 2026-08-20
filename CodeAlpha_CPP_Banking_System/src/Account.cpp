#include "Account.h"
#include <sstream>
#include <stdexcept>

std::string accountTypeToString(AccountType type) {
    return type == AccountType::SAVINGS ? "SAVINGS" : "CURRENT";
}

AccountType accountTypeFromString(const std::string& text) {
    if (text == "SAVINGS") return AccountType::SAVINGS;
    if (text == "CURRENT") return AccountType::CURRENT;
    throw std::invalid_argument("Unknown account type: " + text);
}

std::string accountStatusToString(AccountStatus status) {
    switch (status) {
        case AccountStatus::ACTIVE: return "ACTIVE";
        case AccountStatus::FROZEN: return "FROZEN";
        case AccountStatus::CLOSED: return "CLOSED";
    }
    return "ACTIVE";
}

AccountStatus accountStatusFromString(const std::string& text) {
    if (text == "ACTIVE") return AccountStatus::ACTIVE;
    if (text == "FROZEN") return AccountStatus::FROZEN;
    if (text == "CLOSED") return AccountStatus::CLOSED;
    return AccountStatus::ACTIVE;
}

Account::Account(std::string accountNumber,
                  std::string customerId,
                  AccountType type,
                  long long balancePaise,
                  std::string pinHash)
    : accountNumber_(std::move(accountNumber)),
      customerId_(std::move(customerId)),
      type_(type),
      balancePaise_(balancePaise),
      pinHash_(std::move(pinHash)) {}

void Account::credit(long long amountPaise) {
    balancePaise_ += amountPaise;
}

void Account::debit(long long amountPaise) {
    balancePaise_ -= amountPaise;
}

void Account::recordWithdrawal(long long amountPaise, const std::string& today) {
    if (lastWithdrawalDate_ != today) {
        lastWithdrawalDate_ = today;
        dailyWithdrawnPaise_ = 0;
    }
    dailyWithdrawnPaise_ += amountPaise;
}

namespace {
    std::vector<std::string> splitPipe(const std::string& line) {
        std::vector<std::string> parts;
        std::stringstream ss(line);
        std::string item;
        while (std::getline(ss, item, '|')) {
            parts.push_back(item);
        }
        return parts;
    }

    std::string joinComma(const std::vector<std::string>& items) {
        std::ostringstream oss;
        for (size_t i = 0; i < items.size(); ++i) {
            if (i) oss << ",";
            oss << items[i];
        }
        return oss.str();
    }

    std::vector<std::string> splitComma(const std::string& text) {
        std::vector<std::string> parts;
        if (text.empty()) return parts;
        std::stringstream ss(text);
        std::string item;
        while (std::getline(ss, item, ',')) {
            if (!item.empty()) parts.push_back(item);
        }
        return parts;
    }
}

std::string Account::serialize() const {
    std::ostringstream oss;
    oss << accountNumber_ << "|"
        << customerId_ << "|"
        << accountTypeToString(type_) << "|"
        << balancePaise_ << "|"
        << accountStatusToString(status_) << "|"
        << pinHash_ << "|"
        << dailyWithdrawnPaise_ << "|"
        << lastWithdrawalDate_ << "|"
        << joinComma(transactionIds_);
    return oss.str();
}

Account Account::deserialize(const std::string& line) {
    auto parts = splitPipe(line);
    while (parts.size() < 9) parts.emplace_back("");

    Account acc;
    acc.accountNumber_ = parts[0];
    acc.customerId_ = parts[1];
    try {
        acc.type_ = accountTypeFromString(parts[2]);
    } catch (...) {
        acc.type_ = AccountType::SAVINGS;
    }
    try {
        acc.balancePaise_ = std::stoll(parts[3]);
    } catch (...) {
        acc.balancePaise_ = 0;
    }
    acc.status_ = accountStatusFromString(parts[4]);
    acc.pinHash_ = parts[5];
    try {
        acc.dailyWithdrawnPaise_ = std::stoll(parts[6]);
    } catch (...) {
        acc.dailyWithdrawnPaise_ = 0;
    }
    acc.lastWithdrawalDate_ = parts[7];
    acc.transactionIds_ = splitComma(parts[8]);
    return acc;
}
