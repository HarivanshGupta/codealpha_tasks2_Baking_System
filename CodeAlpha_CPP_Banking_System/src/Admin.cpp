#include "Admin.h"

Admin::Admin(Bank& bank) : bank_(bank) {}

bool Admin::login(const std::string& username, const std::string& password) {
    loggedIn_ = bank_.adminLogin(username, password);
    return loggedIn_;
}

bool Admin::freezeAccount(const std::string& accountNumber, std::string& error) {
    if (!loggedIn_) {
        error = "Admin authentication required.";
        return false;
    }
    return bank_.freezeAccount(accountNumber, error);
}

bool Admin::unfreezeAccount(const std::string& accountNumber, std::string& error) {
    if (!loggedIn_) {
        error = "Admin authentication required.";
        return false;
    }
    return bank_.unfreezeAccount(accountNumber, error);
}

std::vector<const Account*> Admin::searchAccounts(const std::string& query) const {
    if (!loggedIn_) return {};
    return bank_.searchAccounts(query);
}

Bank::Stats Admin::getStats() const {
    return bank_.getStats();
}
