#pragma once
// Account.h
// ---------------------------------------------------------------------------
// Represents a bank account belonging to a customer. Holds balance,
// authentication data (hashed PIN), status and daily withdrawal tracking.
// Business rules (deposit/withdraw/transfer validation) live in Bank; this
// class exposes safe, encapsulated mutators used by Bank to apply changes
// after validation has already passed.
// ---------------------------------------------------------------------------
#include <string>
#include <vector>

enum class AccountType { SAVINGS, CURRENT };
enum class AccountStatus { ACTIVE, FROZEN, CLOSED };

std::string accountTypeToString(AccountType type);
AccountType accountTypeFromString(const std::string& text);

std::string accountStatusToString(AccountStatus status);
AccountStatus accountStatusFromString(const std::string& text);

class Account {
public:
    Account() = default;
    Account(std::string accountNumber,
            std::string customerId,
            AccountType type,
            long long balancePaise,
            std::string pinHash);

    // --- Identity / classification ---
    const std::string& getAccountNumber() const { return accountNumber_; }
    const std::string& getCustomerId() const { return customerId_; }
    AccountType getType() const { return type_; }
    AccountStatus getStatus() const { return status_; }

    bool isActive() const { return status_ == AccountStatus::ACTIVE; }

    // --- Balance ---
    long long getBalancePaise() const { return balancePaise_; }
    void credit(long long amountPaise);          // increases balance (deposit/interest/incoming transfer)
    void debit(long long amountPaise);            // decreases balance (withdrawal/outgoing transfer)

    // --- Status management ---
    void setStatus(AccountStatus status) { status_ = status; }

    // --- Authentication ---
    const std::string& getPinHash() const { return pinHash_; }
    void setPinHash(const std::string& hash) { pinHash_ = hash; }

    // --- Daily withdrawal tracking ---
    long long getDailyWithdrawnPaise() const { return dailyWithdrawnPaise_; }
    const std::string& getLastWithdrawalDate() const { return lastWithdrawalDate_; }
    // Resets the running daily total if the stored date differs from today,
    // then records the additional amount withdrawn today.
    void recordWithdrawal(long long amountPaise, const std::string& today);

    // --- Transaction history references ---
    void addTransactionId(const std::string& txnId) { transactionIds_.push_back(txnId); }
    const std::vector<std::string>& getTransactionIds() const { return transactionIds_; }

    // Persistence
    std::string serialize() const;
    static Account deserialize(const std::string& line);

private:
    std::string accountNumber_;
    std::string customerId_;
    AccountType type_{AccountType::SAVINGS};
    long long balancePaise_{0};
    AccountStatus status_{AccountStatus::ACTIVE};
    std::string pinHash_;
    long long dailyWithdrawnPaise_{0};
    std::string lastWithdrawalDate_;
    std::vector<std::string> transactionIds_;
};
