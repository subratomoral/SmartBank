
#pragma once

#include <cstdint>
#include <string>

class BankAccount {
private:
  std::int64_t balanceInPaise;
  std::string accountNumber;
  std::string accountHolderName;
  std::string phoneNumber;
  std::string emailAddress;
  std::string address;

public:
  BankAccount(std::string accountHolderName, std::string accountNumber,
              std::int64_t initialBalanceInPaise, std::string phoneNumber,
              std::string emailAddress, std::string address);

  void deposit(std::int64_t amountInPaise);
  void withdraw(std::int64_t amountInPaise);

  void transferTo(BankAccount &recipient, std::int64_t amountInPaise);

  void updateAccountDetails(std::string accountHolderName,
                            std::string phoneNumber, std::string emailAddress,
                            std::string address);

  std::int64_t getBalance() const;

  const std::string &getAccountNumber() const;
  const std::string &getAccountHolderName() const;
  const std::string &getPhoneNumber() const;
  const std::string &getEmailAddress() const;
  const std::string &getAddress() const;
};
