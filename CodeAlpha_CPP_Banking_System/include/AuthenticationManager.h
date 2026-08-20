#pragma once
// AuthenticationManager.h
// ---------------------------------------------------------------------------
// Handles PIN hashing/verification and login-attempt/lockout tracking for
// customer accounts.
//
// IMPORTANT (educational disclaimer):
// The "hashing" used here is a simple salted std::hash combination from the
// C++ standard library. It is NOT a cryptographically secure algorithm
// (unlike bcrypt/argon2/PBKDF2 used in real banking systems) and must never
// be used in a real financial application. It exists purely so that PINs
// are not stored as plain text in the local demo data files.
// ---------------------------------------------------------------------------
#include <string>
#include <map>

class AuthenticationManager {
public:
    // Produces a deterministic, non-reversible-in-practice string for a PIN.
    static std::string hashPin(const std::string& pin, const std::string& salt);

    bool verifyPin(const std::string& accountNumber,
                    const std::string& pin,
                    const std::string& salt,
                    const std::string& storedHash);

    // Called after a failed PIN attempt. Locks the account after
    // BankConfig::MAX_LOGIN_ATTEMPTS consecutive failures.
    void recordFailedAttempt(const std::string& accountNumber);

    // Clears failed-attempt tracking after a successful login.
    void recordSuccess(const std::string& accountNumber);

    // True while the account is within its temporary lockout window.
    bool isLocked(const std::string& accountNumber) const;

    int attemptsRemaining(const std::string& accountNumber) const;

private:
    std::map<std::string, int> failedAttempts_;
    std::map<std::string, long long> lockUntilEpochSeconds_;
};
