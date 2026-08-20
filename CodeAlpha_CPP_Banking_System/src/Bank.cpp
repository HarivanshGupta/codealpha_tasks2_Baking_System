#include "Bank.h"
#include "Config.h"
#include "FileManager.h"
#include "Validator.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cctype>

Bank::Bank() : nextAccountSeq_(10000001), nextTransactionSeq_(1) {}

// ---------------------------------------------------------------------------
// Persistence
// ---------------------------------------------------------------------------

void Bank::loadAll() {
    FileManager::ensureDataFilesExist();
    customers_ = FileManager::loadCustomers();
    accounts_ = FileManager::loadAccounts();
    transactions_ = FileManager::loadTransactions();
    recalculateSequencesFromLoadedData();
}

bool Bank::saveAll() const {
    bool ok = true;
    ok &= FileManager::saveCustomers(customers_);
    ok &= FileManager::saveAccounts(accounts_);
    ok &= FileManager::saveTransactions(transactions_);
    return ok;
}

void Bank::recalculateSequencesFromLoadedData() {
    long long maxAccountSeq = 10000000;
    for (const auto& acc : accounts_) {
        try {
            long long n = std::stoll(acc.getAccountNumber());
            if (n > maxAccountSeq) maxAccountSeq = n;
        } catch (...) { /* ignore malformed numbers */ }
    }
    nextAccountSeq_ = maxAccountSeq + 1;

    long long maxTxnSeq = 0;
    for (const auto& txn : transactions_) {
        const std::string& id = txn.getId();
        if (id.rfind("TXN", 0) == 0) {
            try {
                long long n = std::stoll(id.substr(3));
                if (n > maxTxnSeq) maxTxnSeq = n;
            } catch (...) { /* ignore malformed ids */ }
        }
    }
    nextTransactionSeq_ = maxTxnSeq + 1;
}

std::string Bank::generateAccountNumber() {
    std::ostringstream oss;
    oss << nextAccountSeq_++;
    return oss.str();
}

std::string Bank::generateTransactionId() {
    std::ostringstream oss;
    oss << "TXN" << std::setw(6) << std::setfill('0') << nextTransactionSeq_++;
    return oss.str();
}

// ---------------------------------------------------------------------------
// Customer management
// ---------------------------------------------------------------------------

Customer* Bank::findCustomer(const std::string& customerId) {
    auto it = std::find_if(customers_.begin(), customers_.end(),
                            [&](const Customer& c) { return c.getCustomerId() == customerId; });
    return it == customers_.end() ? nullptr : &(*it);
}

const Customer* Bank::findCustomer(const std::string& customerId) const {
    auto it = std::find_if(customers_.begin(), customers_.end(),
                            [&](const Customer& c) { return c.getCustomerId() == customerId; });
    return it == customers_.end() ? nullptr : &(*it);
}

bool Bank::registerCustomer(const std::string& customerId,
                             const std::string& name,
                             const std::string& phone,
                             const std::string& address,
                             std::string& error) {
    if (!Validator::isNonEmpty(customerId)) {
        error = "Customer ID cannot be empty.";
        return false;
    }
    if (!Validator::isValidName(name)) {
        error = "Invalid name. Use letters and spaces only.";
        return false;
    }
    if (!Validator::isValidPhone(phone)) {
        error = "Invalid phone number.";
        return false;
    }
    if (!Validator::isValidAddress(address)) {
        error = "Address cannot be empty.";
        return false;
    }
    if (findCustomer(customerId) != nullptr) {
        error = "Duplicate customer ID.";
        return false;
    }

    customers_.emplace_back(customerId, name, phone, address);
    return true;
}

// ---------------------------------------------------------------------------
// Account management
// ---------------------------------------------------------------------------

Account* Bank::findAccount(const std::string& accountNumber) {
    auto it = std::find_if(accounts_.begin(), accounts_.end(),
                            [&](const Account& a) { return a.getAccountNumber() == accountNumber; });
    return it == accounts_.end() ? nullptr : &(*it);
}

const Account* Bank::findAccount(const std::string& accountNumber) const {
    auto it = std::find_if(accounts_.begin(), accounts_.end(),
                            [&](const Account& a) { return a.getAccountNumber() == accountNumber; });
    return it == accounts_.end() ? nullptr : &(*it);
}

bool Bank::createAccount(const std::string& customerId,
                          AccountType type,
                          long long initialDepositPaise,
                          const std::string& pin,
                          std::string& outAccountNumber,
                          std::string& error) {
    Customer* customer = findCustomer(customerId);
    if (customer == nullptr) {
        error = "Customer not found.";
        return false;
    }
    if (initialDepositPaise < 0) {
        error = "Initial deposit cannot be negative.";
        return false;
    }
    if (!Validator::isValidPin(pin)) {
        error = "Invalid PIN. Must be numeric and 4-6 digits.";
        return false;
    }

    std::string accountNumber = generateAccountNumber();
    std::string pinHash = AuthenticationManager::hashPin(pin, accountNumber);

    accounts_.emplace_back(accountNumber, customerId, type, initialDepositPaise, pinHash);
    customer->addAccountNumber(accountNumber);

    if (initialDepositPaise > 0) {
        recordTransaction(TransactionType::DEPOSIT, accountNumber, "", initialDepositPaise,
                           TransactionStatus::SUCCESS, "Initial deposit on account opening");
        Account* acc = findAccount(accountNumber);
        acc->addTransactionId(transactions_.back().getId());
    }

    outAccountNumber = accountNumber;
    return true;
}

// ---------------------------------------------------------------------------
// Authentication
// ---------------------------------------------------------------------------

bool Bank::customerLogin(const std::string& accountNumber, const std::string& pin, std::string& error) {
    Account* account = findAccount(accountNumber);
    if (account == nullptr) {
        error = "Account not found.";
        return false;
    }
    if (account->getStatus() == AccountStatus::CLOSED) {
        error = "Account is closed.";
        return false;
    }
    if (auth_.isLocked(accountNumber)) {
        error = "Account temporarily locked due to repeated failed login attempts.";
        return false;
    }
    bool ok = auth_.verifyPin(accountNumber, pin, accountNumber, account->getPinHash());
    if (!ok) {
        auth_.recordFailedAttempt(accountNumber);
        int remaining = auth_.attemptsRemaining(accountNumber);
        if (remaining <= 0) {
            error = "Invalid PIN. Account locked due to too many failed attempts.";
        } else {
            error = "Invalid PIN. Attempts remaining: " + std::to_string(remaining);
        }
        return false;
    }
    auth_.recordSuccess(accountNumber);
    return true;
}

bool Bank::adminLogin(const std::string& username, const std::string& password) const {
    return username == BankConfig::ADMIN_USERNAME && password == BankConfig::ADMIN_PASSWORD;
}

// ---------------------------------------------------------------------------
// Core banking operations
// ---------------------------------------------------------------------------

Transaction& Bank::recordTransaction(TransactionType type,
                                      const std::string& accountNumber,
                                      const std::string& relatedAccountNumber,
                                      long long amountPaise,
                                      TransactionStatus status,
                                      const std::string& description) {
    std::string id = generateTransactionId();
    transactions_.emplace_back(id, type, accountNumber, relatedAccountNumber,
                                amountPaise, BankConfig::currentDateTimeString(), status, description);
    return transactions_.back();
}

bool Bank::wouldExceedDailyLimit(const Account& account, long long amountPaise) const {
    std::string today = BankConfig::currentDateString();
    long long alreadyWithdrawn = (account.getLastWithdrawalDate() == today)
                                      ? account.getDailyWithdrawnPaise()
                                      : 0;
    return (alreadyWithdrawn + amountPaise) > BankConfig::DAILY_WITHDRAWAL_LIMIT_PAISE;
}

bool Bank::deposit(const std::string& accountNumber, long long amountPaise, std::string& error) {
    Account* account = findAccount(accountNumber);
    if (account == nullptr) {
        error = "Account not found.";
        return false;
    }
    if (!Validator::isPositiveAmount(amountPaise)) {
        error = "Invalid amount.";
        return false;
    }
    if (!account->isActive()) {
        error = (account->getStatus() == AccountStatus::FROZEN)
                    ? "Account is currently frozen."
                    : "Account is closed.";
        return false;
    }

    account->credit(amountPaise);
    Transaction& txn = recordTransaction(TransactionType::DEPOSIT, accountNumber, "", amountPaise,
                                          TransactionStatus::SUCCESS, "Cash deposit");
    account->addTransactionId(txn.getId());
    return true;
}

bool Bank::withdraw(const std::string& accountNumber, long long amountPaise, std::string& error) {
    Account* account = findAccount(accountNumber);
    if (account == nullptr) {
        error = "Account not found.";
        return false;
    }
    if (!Validator::isPositiveAmount(amountPaise)) {
        error = "Invalid amount.";
        return false;
    }
    if (!account->isActive()) {
        error = (account->getStatus() == AccountStatus::FROZEN)
                    ? "Account is currently frozen."
                    : "Account is closed.";
        return false;
    }
    if (amountPaise > account->getBalancePaise()) {
        error = "Insufficient balance.";
        return false;
    }
    if (wouldExceedDailyLimit(*account, amountPaise)) {
        error = "Daily withdrawal limit exceeded.";
        return false;
    }

    account->debit(amountPaise);
    account->recordWithdrawal(amountPaise, BankConfig::currentDateString());
    Transaction& txn = recordTransaction(TransactionType::WITHDRAWAL, accountNumber, "", amountPaise,
                                          TransactionStatus::SUCCESS, "Cash withdrawal");
    account->addTransactionId(txn.getId());
    return true;
}

bool Bank::transfer(const std::string& fromAccountNumber,
                     const std::string& toAccountNumber,
                     long long amountPaise,
                     std::string& error) {
    if (fromAccountNumber == toAccountNumber) {
        error = "Source and destination accounts must be different.";
        return false;
    }

    Account* from = findAccount(fromAccountNumber);
    if (from == nullptr) {
        error = "Source account not found.";
        return false;
    }
    Account* to = findAccount(toAccountNumber);
    if (to == nullptr) {
        error = "Destination account does not exist.";
        return false;
    }
    if (!Validator::isPositiveAmount(amountPaise)) {
        error = "Invalid amount.";
        return false;
    }
    if (!from->isActive()) {
        error = (from->getStatus() == AccountStatus::FROZEN)
                    ? "Source account is currently frozen."
                    : "Source account is closed.";
        return false;
    }
    if (!to->isActive()) {
        error = (to->getStatus() == AccountStatus::FROZEN)
                    ? "Destination account is currently frozen."
                    : "Destination account is closed.";
        return false;
    }
    if (amountPaise > from->getBalancePaise()) {
        error = "Insufficient balance.";
        return false;
    }
    if (wouldExceedDailyLimit(*from, amountPaise)) {
        error = "Daily withdrawal limit exceeded.";
        return false;
    }

    // All validation passed above; only now do we mutate state, so a
    // failed validation never leaves one account debited without the
    // other being credited (see requirement: transfer atomicity).
    from->debit(amountPaise);
    from->recordWithdrawal(amountPaise, BankConfig::currentDateString());
    to->credit(amountPaise);

    Transaction& outTxn = recordTransaction(TransactionType::TRANSFER, fromAccountNumber, toAccountNumber,
                                             amountPaise, TransactionStatus::SUCCESS,
                                             "Transfer to " + toAccountNumber);
    from->addTransactionId(outTxn.getId());

    Transaction& inTxn = recordTransaction(TransactionType::TRANSFER, toAccountNumber, fromAccountNumber,
                                            amountPaise, TransactionStatus::SUCCESS,
                                            "Transfer from " + fromAccountNumber);
    to->addTransactionId(inTxn.getId());

    return true;
}

bool Bank::applySavingsInterest(const std::string& accountNumber, long long& interestPaise, std::string& error) {
    Account* account = findAccount(accountNumber);
    if (account == nullptr) {
        error = "Account not found.";
        return false;
    }
    if (account->getType() != AccountType::SAVINGS) {
        error = "Interest can only be applied to SAVINGS accounts.";
        return false;
    }
    if (!account->isActive()) {
        error = (account->getStatus() == AccountStatus::FROZEN)
                    ? "Account is currently frozen."
                    : "Account is closed.";
        return false;
    }

    // Simplified periodic interest: treats the call as crediting interest
    // for a single day using the configured annual rate.
    //   Interest = Balance x AnnualRate x Days / 365   (Days = 1 here)
    double raw = static_cast<double>(account->getBalancePaise()) *
                 BankConfig::SAVINGS_ANNUAL_INTEREST_RATE / 365.0;
    interestPaise = static_cast<long long>(raw + 0.5); // round to nearest paisa

    if (interestPaise <= 0) {
        error = "Calculated interest is zero for the current balance.";
        return false;
    }

    account->credit(interestPaise);
    Transaction& txn = recordTransaction(TransactionType::INTEREST, accountNumber, "", interestPaise,
                                          TransactionStatus::SUCCESS,
                                          "Simple daily interest credit (demo calculation)");
    account->addTransactionId(txn.getId());
    return true;
}

// ---------------------------------------------------------------------------
// Admin operations
// ---------------------------------------------------------------------------

bool Bank::freezeAccount(const std::string& accountNumber, std::string& error) {
    Account* account = findAccount(accountNumber);
    if (account == nullptr) {
        error = "Account not found.";
        return false;
    }
    if (account->getStatus() == AccountStatus::CLOSED) {
        error = "Cannot freeze a closed account.";
        return false;
    }
    account->setStatus(AccountStatus::FROZEN);
    return true;
}

bool Bank::unfreezeAccount(const std::string& accountNumber, std::string& error) {
    Account* account = findAccount(accountNumber);
    if (account == nullptr) {
        error = "Account not found.";
        return false;
    }
    if (account->getStatus() != AccountStatus::FROZEN) {
        error = "Account is not currently frozen.";
        return false;
    }
    account->setStatus(AccountStatus::ACTIVE);
    return true;
}

std::vector<const Account*> Bank::searchAccounts(const std::string& query) const {
    std::vector<const Account*> results;
    std::string lowerQuery = query;
    std::transform(lowerQuery.begin(), lowerQuery.end(), lowerQuery.begin(),
                    [](unsigned char c) { return std::tolower(c); });

    for (const auto& acc : accounts_) {
        bool matchesAccount = acc.getAccountNumber().find(query) != std::string::npos;

        bool matchesCustomer = false;
        const Customer* cust = findCustomer(acc.getCustomerId());
        if (cust != nullptr) {
            std::string lowerName = cust->getName();
            std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(),
                            [](unsigned char c) { return std::tolower(c); });
            matchesCustomer = lowerName.find(lowerQuery) != std::string::npos ||
                               cust->getCustomerId().find(query) != std::string::npos;
        }

        if (matchesAccount || matchesCustomer) {
            results.push_back(&acc);
        }
    }
    return results;
}

Bank::Stats Bank::getStats() const {
    Stats stats;
    stats.totalCustomers = static_cast<int>(customers_.size());
    stats.totalAccounts = static_cast<int>(accounts_.size());
    stats.totalTransactions = static_cast<int>(transactions_.size());
    for (const auto& acc : accounts_) {
        switch (acc.getStatus()) {
            case AccountStatus::ACTIVE: ++stats.activeAccounts; break;
            case AccountStatus::FROZEN: ++stats.frozenAccounts; break;
            case AccountStatus::CLOSED: ++stats.closedAccounts; break;
        }
    }
    return stats;
}

// ---------------------------------------------------------------------------
// Transaction history
// ---------------------------------------------------------------------------

std::vector<Transaction> Bank::getAllTransactionsForAccount(const std::string& accountNumber) const {
    std::vector<Transaction> results;
    for (const auto& txn : transactions_) {
        if (txn.getAccountNumber() == accountNumber) {
            results.push_back(txn);
        }
    }
    return results;
}

std::vector<Transaction> Bank::getRecentTransactions(const std::string& accountNumber, size_t count) const {
    std::vector<Transaction> all = getAllTransactionsForAccount(accountNumber);
    if (all.size() <= count) return all;
    return std::vector<Transaction>(all.end() - static_cast<long>(count), all.end());
}

const Transaction* Bank::findTransaction(const std::string& transactionId) const {
    auto it = std::find_if(transactions_.begin(), transactions_.end(),
                            [&](const Transaction& t) { return t.getId() == transactionId; });
    return it == transactions_.end() ? nullptr : &(*it);
}
