#include "Customer.h"
#include <sstream>

std::string customerStatusToString(CustomerStatus status) {
    return status == CustomerStatus::ACTIVE ? "ACTIVE" : "INACTIVE";
}

CustomerStatus customerStatusFromString(const std::string& text) {
    return text == "INACTIVE" ? CustomerStatus::INACTIVE : CustomerStatus::ACTIVE;
}

Customer::Customer(std::string customerId,
                    std::string name,
                    std::string phone,
                    std::string address)
    : customerId_(std::move(customerId)),
      name_(std::move(name)),
      phone_(std::move(phone)),
      address_(std::move(address)) {}

void Customer::addAccountNumber(const std::string& accountNumber) {
    if (!hasAccount(accountNumber)) {
        accountNumbers_.push_back(accountNumber);
    }
}

bool Customer::hasAccount(const std::string& accountNumber) const {
    return std::find(accountNumbers_.begin(), accountNumbers_.end(), accountNumber)
           != accountNumbers_.end();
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

std::string Customer::serialize() const {
    std::ostringstream oss;
    oss << customerId_ << "|"
        << name_ << "|"
        << phone_ << "|"
        << address_ << "|"
        << customerStatusToString(status_) << "|"
        << joinComma(accountNumbers_);
    return oss.str();
}

Customer Customer::deserialize(const std::string& line) {
    auto parts = splitPipe(line);
    while (parts.size() < 6) parts.emplace_back("");

    Customer c;
    c.customerId_ = parts[0];
    c.name_ = parts[1];
    c.phone_ = parts[2];
    c.address_ = parts[3];
    c.status_ = customerStatusFromString(parts[4]);
    c.accountNumbers_ = splitComma(parts[5]);
    return c;
}
