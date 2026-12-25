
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
                         std::string toAccount, TransactionType type)
    : transactionId(std::move(transactionId)), amountInPaise(amountInPaise),
      timestamp(std::move(timestamp)), fromAccount(std::move(fromAccount)),
      toAccount(std::move(toAccount)), type(type) {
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
      type != TransactionType::Transfer) {

    throw std::invalid_argument("Invalid transaction type");
  }

  // Account validation based on transaction type
  if (type == TransactionType::Deposit) {

    if (isBlank(this->toAccount) || !isBlank(this->fromAccount)) {

      throw std::invalid_argument("Invalid deposit account details");
    }
  }

  else if (type == TransactionType::Withdrawal) {

    if (isBlank(this->fromAccount) || !isBlank(this->toAccount)) {

      throw std::invalid_argument("Invalid withdrawal account details");
    }
  }

  else if (type == TransactionType::Transfer) {

    if (isBlank(this->fromAccount) || isBlank(this->toAccount)) {

      throw std::invalid_argument(
          "Both sender and receiver accounts are required");
    }

    if (this->fromAccount == this->toAccount) {
      throw std::invalid_argument(
          "Sender and receiver cannot be the same account");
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
