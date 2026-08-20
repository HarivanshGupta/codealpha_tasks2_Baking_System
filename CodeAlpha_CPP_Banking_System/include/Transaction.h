#pragma once
// Transaction.h
// ---------------------------------------------------------------------------
// Represents a single financial event (deposit, withdrawal, transfer or
// interest credit) recorded against one or two accounts.
// ---------------------------------------------------------------------------
#include <string>

enum class TransactionType { DEPOSIT, WITHDRAWAL, TRANSFER, INTEREST };
enum class TransactionStatus { SUCCESS, FAILED };

std::string transactionTypeToString(TransactionType type);
TransactionType transactionTypeFromString(const std::string& text);

std::string transactionStatusToString(TransactionStatus status);
TransactionStatus transactionStatusFromString(const std::string& text);

class Transaction {
public:
    Transaction() = default;
    Transaction(std::string id,
                TransactionType type,
                std::string accountNumber,
                std::string relatedAccountNumber,
                long long amountPaise,
                std::string timestamp,
                TransactionStatus status,
                std::string description);

    const std::string& getId() const { return id_; }
    TransactionType getType() const { return type_; }
    const std::string& getAccountNumber() const { return accountNumber_; }
    const std::string& getRelatedAccountNumber() const { return relatedAccountNumber_; }
    long long getAmountPaise() const { return amountPaise_; }
    const std::string& getTimestamp() const { return timestamp_; }
    TransactionStatus getStatus() const { return status_; }
    const std::string& getDescription() const { return description_; }

    // Pipe-delimited serialization used for local file persistence.
    std::string serialize() const;
    static Transaction deserialize(const std::string& line);

private:
    std::string id_;
    TransactionType type_{TransactionType::DEPOSIT};
    std::string accountNumber_;
    std::string relatedAccountNumber_;
    long long amountPaise_{0};
    std::string timestamp_;
    TransactionStatus status_{TransactionStatus::SUCCESS};
    std::string description_;
};
