// main.cpp
// ---------------------------------------------------------------------------
// Secure OOP Banking Management System
// CodeAlpha C++ Programming Internship — Task 4
//
// Console entry point: presents the main menu, customer menu and admin
// menu, and wires user input to the Bank/Admin business-logic layer.
// This file intentionally contains presentation/menu logic only; all
// banking rules live in Bank.cpp.
// ---------------------------------------------------------------------------
#include <iostream>
#include <iomanip>
#include <limits>
#include <string>
#include <vector>

#include "Bank.h"
#include "Admin.h"
#include "Customer.h"
#include "Account.h"
#include "Transaction.h"
#include "Validator.h"
#include "Config.h"

namespace {

// ---------------------------------------------------------------------------
// Low-level input helpers (never let bad input crash the app)
// ---------------------------------------------------------------------------

std::string trim(const std::string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cin.clear();
        return "";
    }
    return trim(line);
}

int readMenuChoice(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::string line = readLine(prompt);
        int choice;
        if (Validator::parseMenuChoice(line, choice) && choice >= minValue && choice <= maxValue) {
            return choice;
        }
        std::cout << "[ERROR] Invalid menu choice. Enter a number between "
                  << minValue << " and " << maxValue << ".\n";
    }
}

bool readAmountPaise(const std::string& prompt, long long& outPaise) {
    std::string line = readLine(prompt);
    if (!Validator::isValidAmountString(line, outPaise)) {
        std::cout << "[ERROR] Invalid amount.\n";
        return false;
    }
    return true;
}

void printSeparator() {
    std::cout << "========================================\n";
}

void pause() {
    std::cout << "\nPress Enter to continue...";
    std::string dummy;
    std::getline(std::cin, dummy);
}

// ---------------------------------------------------------------------------
// Display helpers
// ---------------------------------------------------------------------------

void printMainMenu() {
    printSeparator();
    std::cout << "        SECURE BANKING SYSTEM\n";
    printSeparator();
    std::cout << "1. Register Customer\n"
                 "2. Create Account\n"
                 "3. Customer Login\n"
                 "4. Admin Login\n"
                 "5. Exit\n";
    printSeparator();
}

void printCustomerMenu() {
    printSeparator();
    std::cout << "          CUSTOMER MENU\n";
    printSeparator();
    std::cout << "1. Account Information\n"
                 "2. Check Balance\n"
                 "3. Deposit Money\n"
                 "4. Withdraw Money\n"
                 "5. Transfer Funds\n"
                 "6. Mini Statement\n"
                 "7. Recent Transactions\n"
                 "8. All Transactions\n"
                 "9. Apply Savings Interest\n"
                 "10. Logout\n";
    printSeparator();
}

void printAdminMenu() {
    printSeparator();
    std::cout << "           ADMIN DASHBOARD\n";
    printSeparator();
    std::cout << "1. View Customers\n"
                 "2. View Accounts\n"
                 "3. Search Account\n"
                 "4. Freeze Account\n"
                 "5. Unfreeze Account\n"
                 "6. View Transactions\n"
                 "7. System Statistics\n"
                 "8. Logout\n";
    printSeparator();
}

void printAccountInfo(const Bank& bank, const Account& account) {
    const Customer* customer = bank.findCustomer(account.getCustomerId());
    printSeparator();
    std::cout << "          ACCOUNT INFORMATION\n";
    printSeparator();
    std::cout << "Account Number : " << account.getAccountNumber() << "\n";
    std::cout << "Account Holder : " << (customer ? customer->getName() : "UNKNOWN") << "\n";
    std::cout << "Customer ID    : " << account.getCustomerId() << "\n";
    std::cout << "Account Type   : " << accountTypeToString(account.getType()) << "\n";
    std::cout << "Account Status : " << accountStatusToString(account.getStatus()) << "\n";
    std::cout << "Balance        : " << BankConfig::formatCurrency(account.getBalancePaise()) << "\n";
    std::cout << "Total Txns     : " << account.getTransactionIds().size() << "\n";
    printSeparator();
}

void printTransactionsTable(const std::vector<Transaction>& txns) {
    printSeparator();
    std::cout << "           TRANSACTION HISTORY\n";
    printSeparator();
    if (txns.empty()) {
        std::cout << "No transactions found.\n";
        printSeparator();
        return;
    }
    std::cout << std::left
               << std::setw(12) << "ID"
               << std::setw(14) << "TYPE"
               << std::setw(18) << "AMOUNT"
               << std::setw(10) << "STATUS" << "\n";
    for (const auto& t : txns) {
        std::cout << std::left
                   << std::setw(12) << t.getId()
                   << std::setw(14) << transactionTypeToString(t.getType())
                   << std::setw(18) << BankConfig::formatCurrency(t.getAmountPaise())
                   << std::setw(10) << transactionStatusToString(t.getStatus()) << "\n";
    }
    printSeparator();
}

void printStatement(const Bank& bank, const Account& account, const std::vector<Transaction>& txns) {
    const Customer* customer = bank.findCustomer(account.getCustomerId());

    // Opening balance = current balance minus the net effect of all
    // listed transactions (reconstructed for display purposes only).
    long long netChange = 0;
    for (const auto& t : txns) {
        bool incoming = (t.getType() == TransactionType::DEPOSIT) ||
                         (t.getType() == TransactionType::INTEREST) ||
                         (t.getType() == TransactionType::TRANSFER && t.getRelatedAccountNumber() != account.getAccountNumber() && t.getAccountNumber() == account.getAccountNumber() && t.getDescription().rfind("Transfer from", 0) == 0);
        if (t.getType() == TransactionType::WITHDRAWAL) {
            netChange -= t.getAmountPaise();
        } else if (t.getType() == TransactionType::DEPOSIT || t.getType() == TransactionType::INTEREST) {
            netChange += t.getAmountPaise();
        } else if (t.getType() == TransactionType::TRANSFER) {
            if (t.getDescription().rfind("Transfer from", 0) == 0) {
                netChange += t.getAmountPaise();
            } else {
                netChange -= t.getAmountPaise();
            }
        }
        (void)incoming;
    }
    long long openingBalance = account.getBalancePaise() - netChange;

    printSeparator();
    std::cout << "           ACCOUNT STATEMENT\n";
    printSeparator();
    std::cout << "\nAccount Holder : " << (customer ? customer->getName() : "UNKNOWN") << "\n";
    std::cout << "Account Number : " << account.getAccountNumber() << "\n";
    std::cout << "Account Type   : " << accountTypeToString(account.getType()) << "\n\n";
    std::cout << "Opening Balance : " << BankConfig::formatCurrency(openingBalance) << "\n\n";

    std::cout << std::left << std::setw(12) << "Date" << std::setw(14) << "Type" << "Amount\n";
    for (const auto& t : txns) {
        std::string sign = "+";
        if (t.getType() == TransactionType::WITHDRAWAL) sign = "-";
        else if (t.getType() == TransactionType::TRANSFER && t.getDescription().rfind("Transfer to", 0) == 0) sign = "-";

        std::string dateOnly = t.getTimestamp().substr(0, 10);
        std::cout << std::left << std::setw(12) << dateOnly
                   << std::setw(14) << transactionTypeToString(t.getType())
                   << sign << BankConfig::formatCurrency(t.getAmountPaise()) << "\n";
    }

    std::cout << "\nCurrent Balance : " << BankConfig::formatCurrency(account.getBalancePaise()) << "\n";
    printSeparator();
}

void printAdminDashboard(const Bank::Stats& stats) {
    printSeparator();
    std::cout << "             ADMIN DASHBOARD\n";
    printSeparator();
    std::cout << "Total Customers : " << stats.totalCustomers << "\n";
    std::cout << "Total Accounts  : " << stats.totalAccounts << "\n";
    std::cout << "Active Accounts : " << stats.activeAccounts << "\n";
    std::cout << "Frozen Accounts : " << stats.frozenAccounts << "\n";
    std::cout << "Closed Accounts : " << stats.closedAccounts << "\n";
    std::cout << "Transactions    : " << stats.totalTransactions << "\n";
    printSeparator();
}

// ---------------------------------------------------------------------------
// Flows
// ---------------------------------------------------------------------------

void handleRegisterCustomer(Bank& bank) {
    std::cout << "\n--- Register Customer ---\n";
    std::string id = readLine("Customer ID: ");
    std::string name = readLine("Name: ");
    std::string phone = readLine("Phone: ");
    std::string address = readLine("Address: ");

    std::string error;
    if (bank.registerCustomer(id, name, phone, address, error)) {
        bank.saveAll();
        std::cout << "[SUCCESS] Customer registered successfully.\n";
    } else {
        std::cout << "[ERROR] " << error << "\n";
    }
}

void handleCreateAccount(Bank& bank) {
    std::cout << "\n--- Create Account ---\n";
    std::string customerId = readLine("Customer ID: ");
    if (bank.findCustomer(customerId) == nullptr) {
        std::cout << "[ERROR] Customer not found.\n";
        return;
    }

    std::cout << "Account Type: 1. SAVINGS  2. CURRENT\n";
    int typeChoice = readMenuChoice("Choice: ", 1, 2);
    AccountType type = (typeChoice == 1) ? AccountType::SAVINGS : AccountType::CURRENT;

    long long initialDepositPaise = 0;
    std::string depositLine = readLine("Initial Deposit (0 for none): ");
    if (depositLine != "0" && !depositLine.empty()) {
        if (!Validator::isValidAmountString(depositLine, initialDepositPaise)) {
            std::cout << "[ERROR] Invalid amount.\n";
            return;
        }
    }

    std::string pin = readLine("Set PIN (4-6 digits): ");

    std::string accountNumber, error;
    if (bank.createAccount(customerId, type, initialDepositPaise, pin, accountNumber, error)) {
        bank.saveAll();
        std::cout << "[SUCCESS] Account created successfully. Account Number: " << accountNumber << "\n";
    } else {
        std::cout << "[ERROR] " << error << "\n";
    }
}

void runCustomerSession(Bank& bank, const std::string& accountNumber) {
    bool loggedIn = true;
    while (loggedIn) {
        printCustomerMenu();
        int choice = readMenuChoice("Choice: ", 1, 10);
        Account* account = bank.findAccount(accountNumber);
        if (account == nullptr) {
            std::cout << "[ERROR] Account no longer exists.\n";
            return;
        }

        switch (choice) {
            case 1:
                printAccountInfo(bank, *account);
                break;
            case 2:
                std::cout << "Balance: " << BankConfig::formatCurrency(account->getBalancePaise()) << "\n";
                break;
            case 3: {
                long long amount;
                if (readAmountPaise("Deposit Amount: ", amount)) {
                    std::string error;
                    if (bank.deposit(accountNumber, amount, error)) {
                        bank.saveAll();
                        std::cout << "[SUCCESS] Deposit completed successfully.\n";
                    } else {
                        std::cout << "[ERROR] " << error << "\n";
                    }
                }
                break;
            }
            case 4: {
                long long amount;
                if (readAmountPaise("Withdrawal Amount: ", amount)) {
                    std::string error;
                    if (bank.withdraw(accountNumber, amount, error)) {
                        bank.saveAll();
                        std::cout << "[SUCCESS] Withdrawal completed successfully.\n";
                    } else {
                        std::cout << "[ERROR] " << error << "\n";
                    }
                }
                break;
            }
            case 5: {
                std::string destination = readLine("Destination Account Number: ");
                long long amount;
                if (readAmountPaise("Transfer Amount: ", amount)) {
                    std::string error;
                    if (bank.transfer(accountNumber, destination, amount, error)) {
                        bank.saveAll();
                        std::cout << "[SUCCESS] Transfer completed successfully.\n";
                    } else {
                        std::cout << "[ERROR] " << error << "\n";
                    }
                }
                break;
            }
            case 6: {
                auto txns = bank.getAllTransactionsForAccount(accountNumber);
                printStatement(bank, *account, txns);
                break;
            }
            case 7: {
                auto txns = bank.getRecentTransactions(accountNumber, 5);
                printTransactionsTable(txns);
                break;
            }
            case 8: {
                auto txns = bank.getAllTransactionsForAccount(accountNumber);
                printTransactionsTable(txns);
                break;
            }
            case 9: {
                long long interest;
                std::string error;
                if (bank.applySavingsInterest(accountNumber, interest, error)) {
                    bank.saveAll();
                    std::cout << "[SUCCESS] Interest applied: " << BankConfig::formatCurrency(interest) << "\n";
                } else {
                    std::cout << "[ERROR] " << error << "\n";
                }
                break;
            }
            case 10:
                loggedIn = false;
                std::cout << "Logged out.\n";
                break;
            default:
                break;
        }
        if (loggedIn) pause();
    }
}

void handleCustomerLogin(Bank& bank) {
    std::cout << "\n--- Customer Login ---\n";
    std::string accountNumber = readLine("Account Number: ");
    std::string pin = readLine("PIN: ");

    std::string error;
    if (bank.customerLogin(accountNumber, pin, error)) {
        std::cout << "[SUCCESS] Login successful.\n";
        runCustomerSession(bank, accountNumber);
    } else {
        std::cout << "[ERROR] " << error << "\n";
    }
}

void runAdminSession(Bank& bank, Admin& admin) {
    bool loggedIn = true;
    while (loggedIn) {
        printAdminMenu();
        int choice = readMenuChoice("Choice: ", 1, 8);

        switch (choice) {
            case 1: {
                printSeparator();
                std::cout << "               CUSTOMERS\n";
                printSeparator();
                for (const auto& c : bank.getCustomers()) {
                    std::cout << c.getCustomerId() << "  " << c.getName()
                               << "  [" << customerStatusToString(c.getStatus()) << "]\n";
                }
                printSeparator();
                break;
            }
            case 2: {
                printSeparator();
                std::cout << "               ACCOUNTS\n";
                printSeparator();
                for (const auto& a : bank.getAccounts()) {
                    std::cout << a.getAccountNumber() << "  "
                               << accountTypeToString(a.getType()) << "  "
                               << BankConfig::formatCurrency(a.getBalancePaise()) << "  ["
                               << accountStatusToString(a.getStatus()) << "]\n";
                }
                printSeparator();
                break;
            }
            case 3: {
                std::string query = readLine("Search (account number, customer name/ID): ");
                auto results = admin.searchAccounts(query);
                if (results.empty()) {
                    std::cout << "No matching accounts found.\n";
                } else {
                    for (const auto* a : results) {
                        std::cout << a->getAccountNumber() << "  "
                                   << accountTypeToString(a->getType()) << "  "
                                   << BankConfig::formatCurrency(a->getBalancePaise()) << "  ["
                                   << accountStatusToString(a->getStatus()) << "]\n";
                    }
                }
                break;
            }
            case 4: {
                std::string accountNumber = readLine("Account Number to Freeze: ");
                std::string error;
                if (admin.freezeAccount(accountNumber, error)) {
                    bank.saveAll();
                    std::cout << "[SUCCESS] Account frozen.\n";
                } else {
                    std::cout << "[ERROR] " << error << "\n";
                }
                break;
            }
            case 5: {
                std::string accountNumber = readLine("Account Number to Unfreeze: ");
                std::string error;
                if (admin.unfreezeAccount(accountNumber, error)) {
                    bank.saveAll();
                    std::cout << "[SUCCESS] Account unfrozen.\n";
                } else {
                    std::cout << "[ERROR] " << error << "\n";
                }
                break;
            }
            case 6: {
                std::string accountNumber = readLine("Account Number: ");
                auto txns = bank.getAllTransactionsForAccount(accountNumber);
                printTransactionsTable(txns);
                break;
            }
            case 7:
                printAdminDashboard(admin.getStats());
                break;
            case 8:
                admin.logout();
                loggedIn = false;
                std::cout << "Logged out.\n";
                break;
            default:
                break;
        }
        if (loggedIn) pause();
    }
}

void handleAdminLogin(Bank& bank, Admin& admin) {
    std::cout << "\n--- Admin Login ---\n";
    std::string username = readLine("Username: ");
    std::string password = readLine("Password: ");

    if (admin.login(username, password)) {
        std::cout << "[SUCCESS] Admin login successful.\n";
        runAdminSession(bank, admin);
    } else {
        std::cout << "[ERROR] Invalid administrator credentials.\n";
    }
}

} // namespace

int main() {
    Bank bank;
    bank.loadAll();
    Admin admin(bank);

    std::cout << "Secure OOP Banking Management System\n";
    std::cout << "(Educational/demo project - NOT production banking software)\n";

    bool running = true;
    while (running) {
        printMainMenu();
        int choice = readMenuChoice("Choice: ", 1, 5);

        switch (choice) {
            case 1: handleRegisterCustomer(bank); break;
            case 2: handleCreateAccount(bank); break;
            case 3: handleCustomerLogin(bank); break;
            case 4: handleAdminLogin(bank, admin); break;
            case 5:
                bank.saveAll();
                std::cout << "Data saved. Goodbye.\n";
                running = false;
                break;
            default:
                break;
        }
    }
    return 0;
}
