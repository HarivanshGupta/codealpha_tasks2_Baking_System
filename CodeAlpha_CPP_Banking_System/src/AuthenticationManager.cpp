#include "AuthenticationManager.h"
#include "Config.h"
#include <chrono>
#include <sstream>
#include <functional>

std::string AuthenticationManager::hashPin(const std::string& pin, const std::string& salt) {
    std::hash<std::string> hasher;
    size_t h = hasher(salt + ":" + pin + ":" + salt);
    std::ostringstream oss;
    oss << std::hex << h;
    return oss.str();
}

bool AuthenticationManager::verifyPin(const std::string& accountNumber,
                                       const std::string& pin,
                                       const std::string& salt,
                                       const std::string& storedHash) {
    (void)accountNumber;
    return hashPin(pin, salt) == storedHash;
}

void AuthenticationManager::recordFailedAttempt(const std::string& accountNumber) {
    int attempts = ++failedAttempts_[accountNumber];
    if (attempts >= BankConfig::MAX_LOGIN_ATTEMPTS) {
        auto now = std::chrono::system_clock::now().time_since_epoch();
        long long nowSeconds = std::chrono::duration_cast<std::chrono::seconds>(now).count();
        lockUntilEpochSeconds_[accountNumber] = nowSeconds + (BankConfig::LOCKOUT_MINUTES * 60);
    }
}

void AuthenticationManager::recordSuccess(const std::string& accountNumber) {
    failedAttempts_[accountNumber] = 0;
    lockUntilEpochSeconds_.erase(accountNumber);
}

bool AuthenticationManager::isLocked(const std::string& accountNumber) const {
    auto it = lockUntilEpochSeconds_.find(accountNumber);
    if (it == lockUntilEpochSeconds_.end()) return false;

    auto now = std::chrono::system_clock::now().time_since_epoch();
    long long nowSeconds = std::chrono::duration_cast<std::chrono::seconds>(now).count();
    return nowSeconds < it->second;
}

int AuthenticationManager::attemptsRemaining(const std::string& accountNumber) const {
    auto it = failedAttempts_.find(accountNumber);
    int used = (it == failedAttempts_.end()) ? 0 : it->second;
    int remaining = BankConfig::MAX_LOGIN_ATTEMPTS - used;
    return remaining < 0 ? 0 : remaining;
}
