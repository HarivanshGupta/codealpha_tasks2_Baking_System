#pragma once
// Bank.h
// ---------------------------------------------------------------------------
// The central orchestrating class for the banking system. Owns all
// customers, accounts and transactions in memory, applies business rules,
// and delegates persistence to FileManager and authentication to
// AuthenticationManager.
// ---------------------------------------------------------------------------
#include <string>
#include <vector>
#include "Customer.h"
#include "Account.h"
#include "Transaction.h"
#include "AuthenticationManager.h"

class Bank {
public:
    struct Stats {
        int totalCustomers{0};
        int totalAccounts{0};
        int activeAccounts{0};
        int frozenAccounts{0};
        int closedAccounts{0};
        int totalTransactions{0};
    };

    Bank();

    // --- Persistence ---
    void loadAll();
    bool saveAll() const;

    // --- Customer management ---
    bool registerCustomer(const std::string& customerId,
                           const std::string& name,
                           const std::string& phone,
                           const std::string& address,
                           std::string& error);

    Customer* findCustomer(const std::string& customerId);
    const Customer* findCustomer(const std::string& customerId) const;

    // --- Account management ---
    bool createAccount(const std::string& customerId,
                        AccountType type,
                        long long initialDepositPaise,
                        const std::string& pin,
                        std::string& outAccountNumber,
                        std::string& error);

    Account* findAccount(const std::string& accountNumber);
    const Account* findAccount(const std::string& accountNumber) const;

    // --- Authentication ---
    bool customerLogin(const std::string& accountNumber, const std::string& pin, std::string& error);
    bool adminLogin(const std::string& username, const std::string& password) const;

    // --- Core banking operations ---
    bool deposit(const std::string& accountNumber, long long amountPaise, std::string& error);
    bool withdraw(const std::string& accountNumber, long long amountPaise, std::string& error);
    bool transfer(const std::string& fromAccountNumber,
                   const std::string& toAccountNumber,
                   long long amountPaise,
                   std::string& error);
    bool applySavingsInterest(const std::string& accountNumber, long long& interestPaise, std::string& error);

    // --- Admin operations ---
    bool freezeAccount(const std::string& accountNumber, std::string& error);
    bool unfreezeAccount(const std::string& accountNumber, std::string& error);
    std::vector<const Account*> searchAccounts(const std::string& query) const;
    Stats getStats() const;

    // --- Transaction history ---
    std::vector<Transaction> getRecentTransactions(const std::string& accountNumber, size_t count) const;
    std::vector<Transaction> getAllTransactionsForAccount(const std::string& accountNumber) const;
    const Transaction* findTransaction(const std::string& transactionId) const;

    // --- Read-only access for admin listings ---
    const std::vector<Customer>& getCustomers() const { return customers_; }
    const std::vector<Account>& getAccounts() const { return accounts_; }
    const std::vector<Transaction>& getTransactions() const { return transactions_; }

private:
    std::vector<Customer> customers_;
    std::vector<Account> accounts_;
    std::vector<Transaction> transactions_;
    AuthenticationManager auth_;

    long long nextAccountSeq_;
    long long nextTransactionSeq_;

    std::string generateAccountNumber();
    std::string generateTransactionId();
    void recalculateSequencesFromLoadedData();

    Transaction& recordTransaction(TransactionType type,
                                    const std::string& accountNumber,
                                    const std::string& relatedAccountNumber,
                                    long long amountPaise,
                                    TransactionStatus status,
                                    const std::string& description);

    bool wouldExceedDailyLimit(const Account& account, long long amountPaise) const;
};
