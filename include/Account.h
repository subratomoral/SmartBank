
#pragma once

#include <cstdint>
#include <string>

class BankAccount {
public:
  enum class AccountStatus { Active, Closed, Frozen };

private:
  std::int64_t balanceInPaise;
  std::string accountNumber;
  std::string accountHolderName;
  std::string phoneNumber;
  std::string emailAddress;
  std::string address;
  AccountStatus status;
  std::string pinSalt;
  std::string pinHash;
  int failedPinAttempts;

public:
  BankAccount(std::string accountHolderName, std::string accountNumber,
              std::int64_t initialBalanceInPaise, std::string phoneNumber,
              std::string emailAddress, std::string address,
              AccountStatus status = AccountStatus::Active,
              std::string pinSalt = "", std::string pinHash = "",
              int failedPinAttempts = 0);

  void deposit(std::int64_t amountInPaise);
  void withdraw(std::int64_t amountInPaise);

  void transferTo(BankAccount &recipient, std::int64_t amountInPaise);

  void updateAccountDetails(std::string accountHolderName,
                            std::string phoneNumber, std::string emailAddress,
                            std::string address);

  void close();
  void freeze();
  void unfreeze();

  bool isActive() const;
  bool isFrozen() const;
  AccountStatus getStatus() const;

  bool hasPin() const;
  void setPin(const std::string &pin);
  bool verifyPin(const std::string &pin);
  const std::string &getPinSalt() const;
  const std::string &getPinHash() const;
  int getFailedPinAttempts() const;

  std::int64_t getBalance() const;

  const std::string &getAccountNumber() const;
  const std::string &getAccountHolderName() const;
  const std::string &getPhoneNumber() const;
  const std::string &getEmailAddress() const;
  const std::string &getAddress() const;
};
