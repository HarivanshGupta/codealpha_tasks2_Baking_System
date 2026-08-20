#include "FileManager.h"
#include "Config.h"
#include <fstream>
#include <sys/stat.h>
#include <cstdio>
#include <iostream>

namespace {

    bool directoryExists(const std::string& path) {
        struct stat info{};
        if (stat(path.c_str(), &info) != 0) return false;
        return (info.st_mode & S_IFDIR) != 0;
    }

    void makeDirectory(const std::string& path) {
#if defined(_WIN32)
        std::string cmd = "mkdir \"" + path + "\" 2> nul";
#else
        std::string cmd = "mkdir -p \"" + path + "\"";
#endif
        std::system(cmd.c_str());
    }

    void ensureFileExists(const std::string& path) {
        std::ifstream test(path);
        if (!test.good()) {
            std::ofstream create(path);
            // Creates an empty file if it did not already exist.
        }
    }

    // Generic safe writer: writes all lines to a temp file, then renames it
    // over the destination. Returns false (and leaves the original file
    // untouched) if anything goes wrong.
    template <typename Container, typename SerializeFn>
    bool safeWriteLines(const std::string& path, const Container& items, SerializeFn serialize) {
        std::string tempPath = path + ".tmp";
        {
            std::ofstream out(tempPath, std::ios::trunc);
            if (!out.is_open()) {
                std::cerr << "[ERROR] Could not open temporary file for writing: " << tempPath << "\n";
                return false;
            }
            for (const auto& item : items) {
                out << serialize(item) << "\n";
            }
            if (!out.good()) {
                std::cerr << "[ERROR] Failed while writing data to " << tempPath << "\n";
                out.close();
                std::remove(tempPath.c_str());
                return false;
            }
        }
        // Replace the original file only after the temp file was written
        // completely and successfully.
        std::remove(path.c_str());
        if (std::rename(tempPath.c_str(), path.c_str()) != 0) {
            std::cerr << "[ERROR] Failed to finalize save for " << path << "\n";
            return false;
        }
        return true;
    }

    template <typename T, typename DeserializeFn>
    std::vector<T> safeReadLines(const std::string& path, DeserializeFn deserialize) {
        std::vector<T> items;
        std::ifstream in(path);
        if (!in.is_open()) {
            // Missing file is not an error: treat as empty data set.
            return items;
        }
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            try {
                items.push_back(deserialize(line));
            } catch (const std::exception& e) {
                std::cerr << "[WARNING] Skipping corrupted record in " << path
                          << ": " << e.what() << "\n";
            } catch (...) {
                std::cerr << "[WARNING] Skipping corrupted record in " << path << "\n";
            }
        }
        return items;
    }
}

namespace FileManager {

void ensureDataFilesExist() {
    if (!directoryExists(BankConfig::DATA_DIR)) {
        makeDirectory(BankConfig::DATA_DIR);
    }
    ensureFileExists(BankConfig::CUSTOMERS_FILE);
    ensureFileExists(BankConfig::ACCOUNTS_FILE);
    ensureFileExists(BankConfig::TRANSACTIONS_FILE);
}

std::vector<Customer> loadCustomers() {
    return safeReadLines<Customer>(BankConfig::CUSTOMERS_FILE, Customer::deserialize);
}

bool saveCustomers(const std::vector<Customer>& customers) {
    return safeWriteLines(BankConfig::CUSTOMERS_FILE, customers,
                           [](const Customer& c) { return c.serialize(); });
}

std::vector<Account> loadAccounts() {
    return safeReadLines<Account>(BankConfig::ACCOUNTS_FILE, Account::deserialize);
}

bool saveAccounts(const std::vector<Account>& accounts) {
    return safeWriteLines(BankConfig::ACCOUNTS_FILE, accounts,
                           [](const Account& a) { return a.serialize(); });
}

std::vector<Transaction> loadTransactions() {
    return safeReadLines<Transaction>(BankConfig::TRANSACTIONS_FILE, Transaction::deserialize);
}

bool saveTransactions(const std::vector<Transaction>& transactions) {
    return safeWriteLines(BankConfig::TRANSACTIONS_FILE, transactions,
                           [](const Transaction& t) { return t.serialize(); });
}

}
