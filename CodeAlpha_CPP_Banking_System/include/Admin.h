#pragma once
// Admin.h
// ---------------------------------------------------------------------------
// Thin wrapper around Bank that exposes the administrator workflow
// (login + delegated operations) separately from normal customer
// operations, per the "separate admin/customer functions" requirement.
// ---------------------------------------------------------------------------
#include <string>
#include <vector>
#include "Bank.h"
#include "Account.h"

class Admin {
public:
    explicit Admin(Bank& bank);

    bool login(const std::string& username, const std::string& password);
    bool isLoggedIn() const { return loggedIn_; }
    void logout() { loggedIn_ = false; }

    // Delegated admin operations (all require isLoggedIn() == true; callers
    // in main.cpp are expected to gate access via the admin menu).
    bool freezeAccount(const std::string& accountNumber, std::string& error);
    bool unfreezeAccount(const std::string& accountNumber, std::string& error);
    std::vector<const Account*> searchAccounts(const std::string& query) const;
    Bank::Stats getStats() const;

private:
    Bank& bank_;
    bool loggedIn_{false};
};
