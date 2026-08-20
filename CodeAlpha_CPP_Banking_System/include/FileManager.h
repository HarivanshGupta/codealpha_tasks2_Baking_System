#pragma once
// FileManager.h
// ---------------------------------------------------------------------------
// Handles all local file persistence for customers, accounts and
// transactions using a simple pipe-delimited text format (one record per
// line). Uses a "write to temp file, then replace" strategy so a failed or
// interrupted save never leaves the original data file corrupted.
// ---------------------------------------------------------------------------
#include <string>
#include <vector>
#include "Customer.h"
#include "Account.h"
#include "Transaction.h"

namespace FileManager {

    // Ensures the data directory (and empty files) exist. Safe to call
    // repeatedly; never throws if things already exist.
    void ensureDataFilesExist();

    std::vector<Customer> loadCustomers();
    bool saveCustomers(const std::vector<Customer>& customers);

    std::vector<Account> loadAccounts();
    bool saveAccounts(const std::vector<Account>& accounts);

    std::vector<Transaction> loadTransactions();
    bool saveTransactions(const std::vector<Transaction>& transactions);
}
