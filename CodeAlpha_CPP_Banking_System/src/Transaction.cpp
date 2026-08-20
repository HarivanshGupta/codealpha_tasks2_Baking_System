#include "Transaction.h"
#include <sstream>
#include <vector>
#include <stdexcept>

std::string transactionTypeToString(TransactionType type) {
    switch (type) {
        case TransactionType::DEPOSIT:    return "DEPOSIT";
        case TransactionType::WITHDRAWAL: return "WITHDRAWAL";
        case TransactionType::TRANSFER:   return "TRANSFER";
        case TransactionType::INTEREST:   return "INTEREST";
    }
    return "UNKNOWN";
}

TransactionType transactionTypeFromString(const std::string& text) {
    if (text == "DEPOSIT")    return TransactionType::DEPOSIT;
    if (text == "WITHDRAWAL") return TransactionType::WITHDRAWAL;
    if (text == "TRANSFER")   return TransactionType::TRANSFER;
    if (text == "INTEREST")   return TransactionType::INTEREST;
    throw std::invalid_argument("Unknown transaction type: " + text);
}

std::string transactionStatusToString(TransactionStatus status) {
    return status == TransactionStatus::SUCCESS ? "SUCCESS" : "FAILED";
}

TransactionStatus transactionStatusFromString(const std::string& text) {
    return text == "SUCCESS" ? TransactionStatus::SUCCESS : TransactionStatus::FAILED;
}

Transaction::Transaction(std::string id,
                          TransactionType type,
                          std::string accountNumber,
                          std::string relatedAccountNumber,
                          long long amountPaise,
                          std::string timestamp,
                          TransactionStatus status,
                          std::string description)
    : id_(std::move(id)),
      type_(type),
      accountNumber_(std::move(accountNumber)),
      relatedAccountNumber_(std::move(relatedAccountNumber)),
      amountPaise_(amountPaise),
      timestamp_(std::move(timestamp)),
      status_(status),
      description_(std::move(description)) {}

namespace {
    // Replaces '|' with a safe placeholder so free-text fields never break
    // the pipe-delimited file format.
    std::string sanitize(const std::string& text) {
        std::string out = text;
        for (auto& c : out) {
            if (c == '|') c = ';';
        }
        return out;
    }

    std::vector<std::string> splitPipe(const std::string& line) {
        std::vector<std::string> parts;
        std::stringstream ss(line);
        std::string item;
        while (std::getline(ss, item, '|')) {
            parts.push_back(item);
        }
        return parts;
    }
}

std::string Transaction::serialize() const {
    std::ostringstream oss;
    oss << id_ << "|"
        << transactionTypeToString(type_) << "|"
        << accountNumber_ << "|"
        << relatedAccountNumber_ << "|"
        << amountPaise_ << "|"
        << timestamp_ << "|"
        << transactionStatusToString(status_) << "|"
        << sanitize(description_);
    return oss.str();
}

Transaction Transaction::deserialize(const std::string& line) {
    auto parts = splitPipe(line);
    while (parts.size() < 8) parts.emplace_back("");

    Transaction txn;
    txn.id_ = parts[0];
    txn.type_ = transactionTypeFromString(parts[1]);
    txn.accountNumber_ = parts[2];
    txn.relatedAccountNumber_ = parts[3];
    try {
        txn.amountPaise_ = std::stoll(parts[4]);
    } catch (...) {
        txn.amountPaise_ = 0;
    }
    txn.timestamp_ = parts[5];
    txn.status_ = transactionStatusFromString(parts[6]);
    txn.description_ = parts[7];
    return txn;
}
