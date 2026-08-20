// test_main.cpp
// ---------------------------------------------------------------------------
// Lightweight, dependency-free test runner for the Secure OOP Banking
// Management System. No external testing framework is used (per project
// scope) — this is plain C++ with simple pass/fail assertions.
//
// Build & run (see tests/README.md for details):
//   g++ -std=c++17 -Iinclude src/*.cpp tests/test_main.cpp -o banking_tests
//   ./banking_tests
// ---------------------------------------------------------------------------
#include <iostream>
#include <string>
#include <cstdlib>

#include "Bank.h"
#include "Admin.h"
#include "Validator.h"
#include "AuthenticationManager.h"
#include "Config.h"

namespace {
    int g_passed = 0;
    int g_failed = 0;

    void reportPass(const std::string& name) {
        ++g_passed;
        std::cout << "[PASS] " << name << "\n";
    }

    void reportFail(const std::string& name, const std::string& detail) {
        ++g_failed;
        std::cout << "[FAIL] " << name << " -- " << detail << "\n";
    }
}

#define CHECK(name, condition)                                   \
    do {                                                          \
        if (condition) {                                          \
            reportPass(name);                                     \
        } else {                                                   \
            reportFail(name, #condition);                          \
        }                                                          \
    } while (0)

int main() {
    std::cout << "Running Secure Banking System test suite...\n";
    std::cout << "----------------------------------------------\n";

    Bank bank;
    std::string err;

    // --- Customer creation ---
    CHECK("Register customer succeeds",
          bank.registerCustomer("CUST001", "Aditi Sharma", "9876543210", "Delhi, India", err));

    // --- Duplicate customer ---
    CHECK("Duplicate customer ID rejected",
          !bank.registerCustomer("CUST001", "Someone Else", "9876500000", "Mumbai", err));

    // Second customer for transfer tests
    bank.registerCustomer("CUST002", "Rohan Verma", "9123456780", "Pune, India", err);

    // --- Account creation ---
    std::string acc1, acc2, accErr;
    CHECK("Create savings account succeeds",
          bank.createAccount("CUST001", AccountType::SAVINGS, 1000000, "1234", acc1, accErr)); // Rs. 10,000

    CHECK("Create current account succeeds",
          bank.createAccount("CUST002", AccountType::CURRENT, 500000, "5678", acc2, accErr)); // Rs. 5,000

    // --- Duplicate account number is impossible by design (sequential
    //     generator); instead verify two accounts got distinct numbers. ---
    CHECK("Generated account numbers are unique", acc1 != acc2);

    // --- Deposit ---
    std::string opErr;
    CHECK("Deposit succeeds", bank.deposit(acc1, 50000, opErr)); // Rs. 500

    // --- Zero / negative deposit ---
    CHECK("Zero deposit rejected", !bank.deposit(acc1, 0, opErr));
    CHECK("Negative deposit rejected", !bank.deposit(acc1, -100, opErr));

    // --- Withdrawal ---
    long long balanceBeforeWithdraw = bank.findAccount(acc1)->getBalancePaise();
    CHECK("Withdrawal succeeds", bank.withdraw(acc1, 20000, opErr)); // Rs. 200
    CHECK("Balance decreased correctly after withdrawal",
          bank.findAccount(acc1)->getBalancePaise() == balanceBeforeWithdraw - 20000);

    // --- Insufficient balance ---
    CHECK("Withdrawal beyond balance rejected",
          !bank.withdraw(acc1, 100000000, opErr));

    // --- Frozen account operations ---
    bank.freezeAccount(acc2, opErr);
    CHECK("Deposit on frozen account rejected", !bank.deposit(acc2, 1000, opErr));
    CHECK("Withdrawal on frozen account rejected", !bank.withdraw(acc2, 1000, opErr));
    bank.unfreezeAccount(acc2, opErr);
    CHECK("Account active again after unfreeze",
          bank.findAccount(acc2)->getStatus() == AccountStatus::ACTIVE);

    // --- Transfer ---
    long long fromBalanceBefore = bank.findAccount(acc1)->getBalancePaise();
    long long toBalanceBefore = bank.findAccount(acc2)->getBalancePaise();
    CHECK("Transfer succeeds", bank.transfer(acc1, acc2, 10000, opErr)); // Rs. 100
    CHECK("Source balance decreased by transfer amount",
          bank.findAccount(acc1)->getBalancePaise() == fromBalanceBefore - 10000);
    CHECK("Destination balance increased by transfer amount",
          bank.findAccount(acc2)->getBalancePaise() == toBalanceBefore + 10000);

    // --- Invalid destination ---
    CHECK("Transfer to nonexistent account rejected",
          !bank.transfer(acc1, "99999999", 1000, opErr));

    // --- Self transfer ---
    CHECK("Self-transfer rejected", !bank.transfer(acc1, acc1, 1000, opErr));

    // --- Failed transfer leaves balances unchanged (atomicity) ---
    long long balBefore1 = bank.findAccount(acc1)->getBalancePaise();
    long long balBefore2 = bank.findAccount(acc2)->getBalancePaise();
    bank.transfer(acc1, acc2, 999999999, opErr); // will fail: insufficient balance
    CHECK("Failed transfer does not change source balance",
          bank.findAccount(acc1)->getBalancePaise() == balBefore1);
    CHECK("Failed transfer does not change destination balance",
          bank.findAccount(acc2)->getBalancePaise() == balBefore2);

    // --- Transaction creation & history ---
    auto historyAcc1 = bank.getAllTransactionsForAccount(acc1);
    CHECK("Transaction history is non-empty after operations", !historyAcc1.empty());

    // --- Daily withdrawal limit ---
    std::string limitAcc, limitErr;
    bank.registerCustomer("CUST003", "Limit Tester", "9000000000", "Chennai", err);
    bank.createAccount("CUST003", AccountType::SAVINGS, 500000000, "1111", limitAcc, limitErr); // huge balance
    std::string dailyErr;
    bool firstWithdrawOk = bank.withdraw(limitAcc, BankConfig::DAILY_WITHDRAWAL_LIMIT_PAISE, dailyErr);
    CHECK("Withdrawal up to daily limit succeeds", firstWithdrawOk);
    CHECK("Withdrawal exceeding daily limit rejected",
          !bank.withdraw(limitAcc, 100, dailyErr));

    // --- Login success / failure / lockout ---
    CHECK("Login with correct PIN succeeds", bank.customerLogin(acc1, "1234", opErr));
    CHECK("Login with wrong PIN fails", !bank.customerLogin(acc1, "0000", opErr));
    CHECK("Login with wrong PIN fails again", !bank.customerLogin(acc1, "0000", opErr));
    CHECK("Login with wrong PIN fails a third time (triggers lock)", !bank.customerLogin(acc1, "0000", opErr));
    CHECK("Account locked after max failed attempts", !bank.customerLogin(acc1, "1234", opErr));

    // --- Freeze / unfreeze ---
    std::string freezeErr;
    CHECK("Freeze account succeeds", bank.freezeAccount(acc2, freezeErr));
    CHECK("Account status is FROZEN", bank.findAccount(acc2)->getStatus() == AccountStatus::FROZEN);
    CHECK("Unfreeze account succeeds", bank.unfreezeAccount(acc2, freezeErr));
    CHECK("Account status is ACTIVE again", bank.findAccount(acc2)->getStatus() == AccountStatus::ACTIVE);

    // --- Savings interest ---
    long long interest;
    std::string interestErr;
    CHECK("Interest applies to SAVINGS account", bank.applySavingsInterest(acc1, interest, interestErr));
    CHECK("Interest does not apply to CURRENT account",
          !bank.applySavingsInterest(acc2, interest, interestErr));

    // --- Admin login ---
    Admin admin(bank);
    CHECK("Admin login with correct credentials succeeds",
          admin.login(BankConfig::ADMIN_USERNAME, BankConfig::ADMIN_PASSWORD));
    CHECK("Admin login with wrong credentials fails",
          !Admin(bank).login("admin", "wrongpassword"));

    // --- Validator checks ---
    CHECK("Validator rejects empty name", !Validator::isValidName(""));
    CHECK("Validator accepts valid PIN", Validator::isValidPin("1234"));
    CHECK("Validator rejects short PIN", !Validator::isValidPin("12"));
    CHECK("Validator rejects non-numeric PIN", !Validator::isValidPin("12ab"));

    // --- Persistence save/load round trip ---
    CHECK("saveAll() succeeds", bank.saveAll());
    Bank reloaded;
    reloaded.loadAll();
    CHECK("Reloaded bank contains previously registered customer",
          reloaded.findCustomer("CUST001") != nullptr);
    CHECK("Reloaded bank contains previously created account",
          reloaded.findAccount(acc1) != nullptr);
    if (reloaded.findAccount(acc1) != nullptr) {
        CHECK("Reloaded account balance matches saved balance",
              reloaded.findAccount(acc1)->getBalancePaise() == bank.findAccount(acc1)->getBalancePaise());
    }

    std::cout << "----------------------------------------------\n";
    std::cout << "Passed: " << g_passed << "  Failed: " << g_failed << "\n";

    return g_failed == 0 ? 0 : 1;
}
