
#pragma once

#include "Account.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class Bank {
private:
  friend class FileStorage;
  std::vector<BankAccount> accounts;

  void removeAccount(const std::string &accountNumber);

public:
  const std::vector<BankAccount> &getAllAccounts() const;

  void closeAccount(const std::string &accountNumber,
                    const std::string &accountHolderName);

  std::string createAccount(const std::string &accountHolderName,
                            const std::string &phoneNumber,
                            const std::string &emailAddress,
                            const std::string &address,
                            std::int64_t initialBalanceInPaise);

  void updateAccountDetails(const std::string &accountNumber,
                            const std::string &accountHolderName,
                            const std::string &phoneNumber,
                            const std::string &emailAddress,
                            const std::string &address);

  BankAccount &findAccount(const std::string &accountNumber);

  const BankAccount &findAccount(const std::string &accountNumber) const;
  void depositIntoAccount(const std::string &accountNumber,
                          std::int64_t amountInPaise);

  void withdrawFromAccount(const std::string &accountNumber,
                           std::int64_t amountInPaise);

  std::size_t getAccountCount() const;

  void transferFunds(const std::string &fromAccountNumber ,const std::string &toAccountNumber , std::int64_t balanceInPaise);
};
