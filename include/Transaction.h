#pragma once
#include <cstdint>
#include <string>

class Transaction {
public:
  enum class TransactionType { Deposit, Withdrawal, Transfer };

private:
  std::string transactionId;
  std::int64_t amountInPaise;
  std::string timestamp;
  std::string fromAccount;
  std::string toAccount;
  TransactionType type;

public:
  Transaction(std::string transactionId, std::int64_t amountInPaise,
              std::string timestamp, std::string fromAccount,
              std::string toAccount, TransactionType type);

  const std::string &getTransactionId() const;
  std::int64_t getAmountInPaise() const;
  const std::string &getTimestamp() const;
  const std::string &getFromAccount() const;
  const std::string &getToAccount() const;
  TransactionType getType() const;
};
