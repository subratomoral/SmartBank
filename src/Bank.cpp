#include "../include/Bank.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <limits>
#include <mutex>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

bool isAccountNumberEmpty(const std::string &accountNumber) {
  return std::all_of(accountNumber.begin(), accountNumber.end(),
                     [](unsigned char ch) { return std::isspace(ch); });
}

const std::vector<BankAccount> &Bank::getAllAccounts() const {
  return accounts;
}

BankAccount &Bank::findAccount(const std::string &accountNumber) {
  auto data = std::find_if(accounts.begin(), accounts.end(),
                           [&accountNumber](const BankAccount &account) {
                             return account.getAccountNumber() == accountNumber;
                           });

  if (data == accounts.end()) {
    throw std::out_of_range("Account not found");
  }

  return *data;
}

const BankAccount &Bank::findAccount(const std::string &accountNumber) const {

  auto data = std::find_if(accounts.begin(), accounts.end(),
                           [&accountNumber](const BankAccount &account) {
                             return account.getAccountNumber() == accountNumber;
                           });

  if (data == accounts.end()) {
    throw std::out_of_range("Account not found");
  }

  return *data;
}

std::string Bank::createAccount(const std::string &accountHolderName,
                                const std::string &phoneNumber,
                                const std::string &emailAddress,
                                const std::string &address,
                                std::int64_t initialBalanceInPaise) {
  if (isAccountNumberEmpty(accountHolderName)) {
    throw std::invalid_argument("Account holder name cannot be empty");
  }

  if (initialBalanceInPaise < 0) {
    throw std::invalid_argument("Initial balance cannot be negative");
  }

  // Get current local date
  std::time_t currentTime = std::time(nullptr);
  std::tm localDate{};

  if (localtime_r(&currentTime, &localDate) == nullptr) {
    throw std::runtime_error("Unable to get current date");
  }

  int month = localDate.tm_mon + 1;
  int year = localDate.tm_year + 1900;

  // Generate account number prefix
  std::ostringstream prefixStream;

  prefixStream << std::setw(2) << std::setfill('0') << month << std::setw(4)
               << std::setfill('0') << year;

  std::string prefix = prefixStream.str();

  // Find highest sequence number
  std::uint32_t sequenceNumber = 1;

  for (const BankAccount &account : accounts) {
    const std::string &existingNumber = account.getAccountNumber();

    if (existingNumber.size() != 12) {
      continue;
    }

    if (existingNumber.substr(0, 6) == prefix) {
      std::uint32_t existingSequence = 0;
      const char *begin = existingNumber.data() + 6;
      const char *end = existingNumber.data() + existingNumber.size();
      auto [ptr, ec] = std::from_chars(begin, end, existingSequence);

      if (ec == std::errc{} && ptr == end && existingSequence >= sequenceNumber) {
        sequenceNumber = existingSequence + 1;
      }
    }
  }

  if (sequenceNumber > 999999) {
    throw std::runtime_error("Monthly account limit reached");
  }

  std::ostringstream accountNumberStream;

  accountNumberStream << prefix << std::setw(6) << std::setfill('0')
                      << sequenceNumber;

  std::string accountNumber = accountNumberStream.str();

  // Create account with all customer details
  accounts.emplace_back(accountHolderName, accountNumber, initialBalanceInPaise,
                        phoneNumber, emailAddress, address);

  return accountNumber;
}

void Bank::depositIntoAccount(const std::string &accountNumber,
                              std::int64_t amountInPaise) {

  if (isAccountNumberEmpty(accountNumber)) {
    throw std::invalid_argument("Account number can't be empty");
  }
  BankAccount &account = findAccount(accountNumber);
  std::string txId = generateTransactionId();
  std::string timestamp = getCurrentTimestamp();
  account.deposit(amountInPaise);
  transactions.emplace_back(std::move(txId), amountInPaise,
                            std::move(timestamp), "", accountNumber,
                            Transaction::TransactionType::Deposit);
  ++nextTransactionNumber;
}

void Bank::withdrawFromAccount(const std::string &accountNumber,
                               std::int64_t amountInPaise) {
  if (isAccountNumberEmpty(accountNumber)) {
    throw std::invalid_argument("Account number can't be empty");
  }
  BankAccount &account = findAccount(accountNumber);
  std::string txId = generateTransactionId();
  std::string timestamp = getCurrentTimestamp();
  account.withdraw(amountInPaise);
  transactions.emplace_back(std::move(txId), amountInPaise,
                            std::move(timestamp), accountNumber, "",
                            Transaction::TransactionType::Withdrawal);
  ++nextTransactionNumber;
}
std::size_t Bank::getAccountCount() const { return accounts.size(); }

void Bank::closeAccount(const std::string &accountNumber,
                        const std::string &accountHolderName) {
  BankAccount &account = findAccount(accountNumber);
  if (account.getAccountHolderName() != accountHolderName) {
    throw std::runtime_error("Account ownership verification failed");
  }
  account.close();
}

void Bank::freezeAccount(const std::string &accountNumber,
                         const std::string &accountHolderName) {
  BankAccount &account = findAccount(accountNumber);
  if (account.getAccountHolderName() != accountHolderName) {
    throw std::runtime_error("Account ownership verification failed");
  }
  account.freeze();
}

void Bank::unfreezeAccount(const std::string &accountNumber,
                           const std::string &accountHolderName) {
  BankAccount &account = findAccount(accountNumber);
  if (account.getAccountHolderName() != accountHolderName) {
    throw std::runtime_error("Account ownership verification failed");
  }
  account.unfreeze();
}

void Bank::setAccountPin(const std::string &accountNumber,
                         const std::string &pin) {
  if (isAccountNumberEmpty(accountNumber)) {
    throw std::invalid_argument("Account number cannot be empty");
  }
  BankAccount &account = findAccount(accountNumber);
  account.setPin(pin);
}

bool Bank::verifyAccountPin(const std::string &accountNumber,
                            const std::string &pin) {
  BankAccount &account = findAccount(accountNumber);
  return account.verifyPin(pin);
}

Transaction &Bank::findTransaction(const std::string &transactionId) {
  auto it = std::find_if(transactions.begin(), transactions.end(),
                         [&transactionId](const Transaction &tx) {
                           return tx.getTransactionId() == transactionId;
                         });
  if (it == transactions.end()) {
    throw std::out_of_range("Transaction not found");
  }
  return *it;
}

const Transaction &
Bank::findTransaction(const std::string &transactionId) const {
  auto it = std::find_if(transactions.begin(), transactions.end(),
                         [&transactionId](const Transaction &tx) {
                           return tx.getTransactionId() == transactionId;
                         });
  if (it == transactions.end()) {
    throw std::out_of_range("Transaction not found");
  }
  return *it;
}

std::string Bank::peekNextTransactionId() const {
  return generateTransactionId();
}

std::string Bank::reverseTransfer(const std::string &originalTransactionId) {
  if (isAccountNumberEmpty(originalTransactionId)) {
    throw std::invalid_argument("Transaction ID cannot be empty");
  }

  Transaction &original = findTransaction(originalTransactionId);
  if (original.getType() != Transaction::TransactionType::Transfer) {
    throw std::runtime_error("Only transfer transactions can be reversed");
  }
  if (original.getStatus() == Transaction::TransactionStatus::Reversed) {
    throw std::runtime_error("Transaction is already reversed");
  }
  if (original.getStatus() != Transaction::TransactionStatus::Committed) {
    throw std::runtime_error("Only committed transfers can be reversed");
  }

  const std::string originalSenderId = original.getFromAccount();
  const std::string originalRecipientId = original.getToAccount();
  const std::int64_t amount = original.getAmountInPaise();

  BankAccount &originalSender = findAccount(originalSenderId);
  BankAccount &originalRecipient = findAccount(originalRecipientId);

  std::string reversalTxId = generateTransactionId();
  std::string timestamp = getCurrentTimestamp();

  // Move funds back from original recipient to original sender atomically
  originalRecipient.transferTo(originalSender, amount);

  original.markReversed();
  transactions.emplace_back(reversalTxId, amount, std::move(timestamp),
                            originalRecipientId, originalSenderId,
                            Transaction::TransactionType::Reversal,
                            Transaction::TransactionStatus::Committed,
                            originalTransactionId, "Transfer reversal");
  ++nextTransactionNumber;
  return reversalTxId;
}

void Bank::recordFailedTransaction(const std::string &fromAccount,
                                   const std::string &toAccount,
                                   std::int64_t amountInPaise,
                                   Transaction::TransactionType type,
                                   const std::string &reason) {
  if (amountInPaise <= 0 || type == Transaction::TransactionType::Reversal) {
    return;
  }
  if (type == Transaction::TransactionType::Transfer &&
      (isAccountNumberEmpty(fromAccount) || isAccountNumberEmpty(toAccount) ||
       fromAccount == toAccount)) {
    return;
  }
  if (type == Transaction::TransactionType::Deposit &&
      (isAccountNumberEmpty(toAccount) || !isAccountNumberEmpty(fromAccount))) {
    return;
  }
  if (type == Transaction::TransactionType::Withdrawal &&
      (isAccountNumberEmpty(fromAccount) || !isAccountNumberEmpty(toAccount))) {
    return;
  }
  if (nextTransactionNumber == std::numeric_limits<std::uint64_t>::max()) {
    return;
  }

  std::string txId = generateTransactionId();
  std::string timestamp = getCurrentTimestamp();
  transactions.emplace_back(std::move(txId), amountInPaise,
                            std::move(timestamp), fromAccount, toAccount, type,
                            Transaction::TransactionStatus::Failed, "", reason);
  ++nextTransactionNumber;
}

std::int64_t
Bank::getTodayTransferTotal(const std::string &accountNumber) const {
  const std::string todayPrefix = getCurrentTimestamp().substr(0, 10);
  std::int64_t total = 0;

  for (const Transaction &tx : transactions) {
    if (tx.getType() != Transaction::TransactionType::Transfer) {
      continue;
    }
    if (tx.getStatus() != Transaction::TransactionStatus::Committed) {
      continue;
    }
    if (tx.getFromAccount() != accountNumber) {
      continue;
    }
    if (tx.getTimestamp().size() < 10 ||
        tx.getTimestamp().compare(0, 10, todayPrefix) != 0) {
      continue;
    }
    if (tx.getAmountInPaise() >
        std::numeric_limits<std::int64_t>::max() - total) {
      return std::numeric_limits<std::int64_t>::max();
    }
    total += tx.getAmountInPaise();
  }

  return total;
}

void Bank::transferFunds(const std::string &fromAccountNumber,
                         const std::string &toAccountNumber,
                         std::int64_t amountInPaise) {
  if (isAccountNumberEmpty(fromAccountNumber) ||
      isAccountNumberEmpty(toAccountNumber)) {
    throw std::invalid_argument("Account number cannot be empty");
  }

  if (fromAccountNumber == toAccountNumber) {
    throw std::invalid_argument("Cannot transfer to the same account");
  }

  BankAccount &sender = findAccount(fromAccountNumber);
  BankAccount &recipient = findAccount(toAccountNumber);

  std::string txId = generateTransactionId();
  std::string timestamp = getCurrentTimestamp();
  sender.transferTo(recipient, amountInPaise);

  transactions.emplace_back(std::move(txId), amountInPaise,
                            std::move(timestamp), fromAccountNumber,
                            toAccountNumber,
                            Transaction::TransactionType::Transfer);
  ++nextTransactionNumber;
}

void Bank::updateAccountDetails(const std::string &accountNumber,
                                const std::string &accountHolderName,
                                const std::string &phoneNumber,
                                const std::string &emailAddress,
                                const std::string &address) {
  if (isAccountNumberEmpty(accountNumber)) {
    throw std::invalid_argument("Account number cannot be empty");
  }

  BankAccount &account = findAccount(accountNumber);

  account.updateAccountDetails(accountHolderName, phoneNumber, emailAddress,
                               address);
}

const std::vector<Transaction> &Bank::getAllTransactions() const {
  return transactions;
}
std::string Bank::generateTransactionId() const {
  if (nextTransactionNumber == std::numeric_limits<std::uint64_t>::max()) {
    throw std::overflow_error("Transaction ID limit reached");
  }
  return "TXN" + std::to_string(nextTransactionNumber);
}
std::string Bank::getCurrentTimestamp() const {
  std::time_t currentTime = std::time(nullptr);

  std::tm localDate{};
  if (localtime_r(&currentTime, &localDate) == nullptr) {
    throw std::runtime_error("Unable to get current timestamp");
  }
  std::ostringstream timestamp;
  timestamp << std::put_time(&localDate, "%Y-%m-%d %H:%M:%S");
  return timestamp.str();
}

bool Bank::hasRecentDuplicate(const std::string &fromAccount,
                              const std::string &toAccount,
                              std::int64_t amountInPaise,
                              Transaction::TransactionType type,
                              std::int64_t windowSeconds) const {
  if (windowSeconds < 0) {
    return false;
  }

  const std::time_t now = std::time(nullptr);

  for (auto it = transactions.rbegin(); it != transactions.rend(); ++it) {
    if (it->getStatus() == Transaction::TransactionStatus::Failed) {
      continue;
    }
    if (it->getType() != type || it->getAmountInPaise() != amountInPaise ||
        it->getFromAccount() != fromAccount ||
        it->getToAccount() != toAccount) {
      continue;
    }

    std::tm txTm{};
    std::istringstream tsStream(it->getTimestamp());
    tsStream >> std::get_time(&txTm, "%Y-%m-%d %H:%M:%S");
    if (tsStream.fail()) {
      continue;
    }
    txTm.tm_isdst = -1;

    const std::time_t txTime = std::mktime(&txTm);
    if (txTime == static_cast<std::time_t>(-1)) {
      continue;
    }

    const double elapsed = std::difftime(now, txTime);
    if (elapsed >= 0.0 && elapsed <= static_cast<double>(windowSeconds)) {
      return true;
    }
  }

  return false;
}

AuditReport Bank::auditLedger() const {
  AuditReport report;
  report.accountsChecked = accounts.size();
  report.transactionsChecked = transactions.size();

  std::unordered_map<std::string, std::int64_t> expected;
  expected.reserve(accounts.size());
  for (const BankAccount &account : accounts) {
    expected[account.getAccountNumber()] = 0;
  }

  std::unordered_set<std::string> seenTxIds;
  seenTxIds.reserve(transactions.size());

  for (const Transaction &transaction : transactions) {
    if (!seenTxIds.insert(transaction.getTransactionId()).second) {
      report.duplicateTransactionIds.push_back(transaction.getTransactionId());
    }

    // Failed transactions never moved money, so skip them in balance math
    if (transaction.getStatus() == Transaction::TransactionStatus::Failed) {
      continue;
    }

    const std::int64_t amount = transaction.getAmountInPaise();
    bool orphan = false;

    switch (transaction.getType()) {
    case Transaction::TransactionType::Deposit: {
      auto toIt = expected.find(transaction.getToAccount());
      if (toIt == expected.end()) {
        orphan = true;
      } else {
        toIt->second += amount;
      }
      break;
    }
    case Transaction::TransactionType::Withdrawal: {
      auto fromIt = expected.find(transaction.getFromAccount());
      if (fromIt == expected.end()) {
        orphan = true;
      } else {
        fromIt->second -= amount;
      }
      break;
    }
    case Transaction::TransactionType::Transfer:
    case Transaction::TransactionType::Reversal: {
      auto fromIt = expected.find(transaction.getFromAccount());
      auto toIt = expected.find(transaction.getToAccount());
      if (fromIt == expected.end()) {
        orphan = true;
      } else {
        fromIt->second -= amount;
      }
      if (toIt == expected.end()) {
        orphan = true;
      } else {
        toIt->second += amount;
      }
      break;
    }
    }

    if (orphan) {
      report.orphanTransactionIds.push_back(transaction.getTransactionId());
    }
  }

  for (const BankAccount &account : accounts) {
    const std::int64_t stored = account.getBalance();
    const std::int64_t computed = expected[account.getAccountNumber()];
    if (stored != computed) {
      report.balanceMismatches.push_back(
          AuditMismatch{account.getAccountNumber(), stored, computed});
    }
  }

  return report;
}
