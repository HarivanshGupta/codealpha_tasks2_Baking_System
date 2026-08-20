#pragma once
// Customer.h
// ---------------------------------------------------------------------------
// Represents a bank customer and the accounts they own.
// ---------------------------------------------------------------------------
#include <string>
#include <vector>
#include <algorithm>

enum class CustomerStatus { ACTIVE, INACTIVE };

std::string customerStatusToString(CustomerStatus status);
CustomerStatus customerStatusFromString(const std::string& text);

class Customer {
public:
    Customer() = default;
    Customer(std::string customerId,
             std::string name,
             std::string phone,
             std::string address);

    const std::string& getCustomerId() const { return customerId_; }
    const std::string& getName() const { return name_; }
    const std::string& getPhone() const { return phone_; }
    const std::string& getAddress() const { return address_; }
    CustomerStatus getStatus() const { return status_; }

    void setName(const std::string& name) { name_ = name; }
    void setPhone(const std::string& phone) { phone_ = phone; }
    void setAddress(const std::string& address) { address_ = address; }
    void setStatus(CustomerStatus status) { status_ = status; }

    void addAccountNumber(const std::string& accountNumber);
    const std::vector<std::string>& getAccountNumbers() const { return accountNumbers_; }
    bool hasAccount(const std::string& accountNumber) const;

    std::string serialize() const;
    static Customer deserialize(const std::string& line);

private:
    std::string customerId_;
    std::string name_;
    std::string phone_;
    std::string address_;
    CustomerStatus status_{CustomerStatus::ACTIVE};
    std::vector<std::string> accountNumbers_;
};
