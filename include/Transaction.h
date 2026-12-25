#pragma once
#include <cstdint>
#include <string>

class Transaction {
public:
  enum class TransactionType { Deposit, Withdrawal, Transfer, Reversal };
  enum class TransactionStatus { Committed, Failed, Reversed };

private:
  std::string transactionId;
  std::int64_t amountInPaise;
  std::string timestamp;
  std::string fromAccount;
  std::string toAccount;
  TransactionType type;
  TransactionStatus status;
  std::string refTransactionId;
  std::string note;

public:
  Transaction(std::string transactionId, std::int64_t amountInPaise,
              std::string timestamp, std::string fromAccount,
              std::string toAccount, TransactionType type,
              TransactionStatus status = TransactionStatus::Committed,
              std::string refTransactionId = "", std::string note = "");

  const std::string &getTransactionId() const;
  std::int64_t getAmountInPaise() const;
  const std::string &getTimestamp() const;
  const std::string &getFromAccount() const;
  const std::string &getToAccount() const;
  TransactionType getType() const;
  TransactionStatus getStatus() const;
  const std::string &getRefTransactionId() const;
  const std::string &getNote() const;

  void markReversed();
};
