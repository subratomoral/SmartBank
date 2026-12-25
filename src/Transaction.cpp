
#include "../include/Transaction.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

bool isBlank(const std::string &value) {
  return std::all_of(value.begin(), value.end(),
                     [](unsigned char ch) { return std::isspace(ch); });
}

} // namespace

Transaction::Transaction(std::string transactionId, std::int64_t amountInPaise,
                         std::string timestamp, std::string fromAccount,
                         std::string toAccount, TransactionType type,
                         TransactionStatus status, std::string refTransactionId,
                         std::string note)
    : transactionId(std::move(transactionId)), amountInPaise(amountInPaise),
      timestamp(std::move(timestamp)), fromAccount(std::move(fromAccount)),
      toAccount(std::move(toAccount)), type(type), status(status),
      refTransactionId(std::move(refTransactionId)), note(std::move(note)) {
  // Transaction ID validation
  if (isBlank(this->transactionId)) {
    throw std::invalid_argument("Transaction ID cannot be empty");
  }

  // Amount validation
  if (amountInPaise <= 0) {
    throw std::invalid_argument("Transaction amount must be greater than zero");
  }

  // Timestamp validation
  if (isBlank(this->timestamp)) {
    throw std::invalid_argument("Transaction timestamp cannot be empty");
  }

  // Transaction type validation
  if (type != TransactionType::Deposit && type != TransactionType::Withdrawal &&
      type != TransactionType::Transfer && type != TransactionType::Reversal) {
    throw std::invalid_argument("Invalid transaction type");
  }

  // Transaction status validation
  if (status != TransactionStatus::Committed &&
      status != TransactionStatus::Failed &&
      status != TransactionStatus::Reversed) {
    throw std::invalid_argument("Invalid transaction status");
  }

  // Account validation based on transaction type
  if (type == TransactionType::Deposit) {
    if (isBlank(this->toAccount) || !isBlank(this->fromAccount)) {
      throw std::invalid_argument("Invalid deposit account details");
    }
  } else if (type == TransactionType::Withdrawal) {
    if (isBlank(this->fromAccount) || !isBlank(this->toAccount)) {
      throw std::invalid_argument("Invalid withdrawal account details");
    }
  } else if (type == TransactionType::Transfer) {
    if (isBlank(this->fromAccount) || isBlank(this->toAccount)) {
      throw std::invalid_argument(
          "Both sender and receiver accounts are required");
    }
    if (this->fromAccount == this->toAccount) {
      throw std::invalid_argument(
          "Sender and receiver cannot be the same account");
    }
  } else if (type == TransactionType::Reversal) {
    if (isBlank(this->fromAccount) || isBlank(this->toAccount)) {
      throw std::invalid_argument(
          "Both sender and receiver accounts are required");
    }
    if (this->fromAccount == this->toAccount) {
      throw std::invalid_argument(
          "Sender and receiver cannot be the same account");
    }
    if (isBlank(this->refTransactionId)) {
      throw std::invalid_argument(
          "Reversal must reference an original transaction ID");
    }
  }
}

const std::string &Transaction::getTransactionId() const {
  return transactionId;
}

std::int64_t Transaction::getAmountInPaise() const { return amountInPaise; }

const std::string &Transaction::getTimestamp() const { return timestamp; }

const std::string &Transaction::getFromAccount() const { return fromAccount; }

const std::string &Transaction::getToAccount() const { return toAccount; }

Transaction::TransactionType Transaction::getType() const { return type; }

Transaction::TransactionStatus Transaction::getStatus() const { return status; }

const std::string &Transaction::getRefTransactionId() const {
  return refTransactionId;
}

const std::string &Transaction::getNote() const { return note; }

void Transaction::markReversed() {
  if (type != TransactionType::Transfer) {
    throw std::runtime_error("Only transfer transactions can be reversed");
  }
  if (status != TransactionStatus::Committed) {
    throw std::runtime_error(
        "Only committed transactions can be marked reversed");
  }
  status = TransactionStatus::Reversed;
}
