
#pragma once

#include "Account.h"
#include "Transaction.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct AuditMismatch {
  std::string accountNumber;
  std::int64_t storedBalanceInPaise;
  std::int64_t expectedBalanceInPaise;
};

struct AuditReport {
  std::size_t accountsChecked = 0;
  std::size_t transactionsChecked = 0;
  std::vector<AuditMismatch> balanceMismatches;
  std::vector<std::string> orphanTransactionIds;
  std::vector<std::string> duplicateTransactionIds;
};

class Bank {
private:
  friend class FileStorage;
  std::vector<BankAccount> accounts;
  std::vector<Transaction> transactions;
  std::uint64_t nextTransactionNumber = 1;

  std::string generateTransactionId() const;
  std::string getCurrentTimestamp() const;

public:
  const std::vector<BankAccount> &getAllAccounts() const;
  const std::vector<Transaction> &getAllTransactions() const;
  void closeAccount(const std::string &accountNumber,
                    const std::string &accountHolderName);
  void freezeAccount(const std::string &accountNumber,
                     const std::string &accountHolderName);
  void unfreezeAccount(const std::string &accountNumber,
                       const std::string &accountHolderName);
  void setAccountPin(const std::string &accountNumber, const std::string &pin);
  bool verifyAccountPin(const std::string &accountNumber,
                        const std::string &pin);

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
  Transaction &findTransaction(const std::string &transactionId);
  const Transaction &findTransaction(const std::string &transactionId) const;
  std::string peekNextTransactionId() const;

  void depositIntoAccount(const std::string &accountNumber,
                          std::int64_t amountInPaise);

  void withdrawFromAccount(const std::string &accountNumber,
                           std::int64_t amountInPaise);

  std::size_t getAccountCount() const;

  void transferFunds(const std::string &fromAccountNumber,
                     const std::string &toAccountNumber,
                     std::int64_t balanceInPaise);

  std::string reverseTransfer(const std::string &originalTransactionId);

  void recordFailedTransaction(const std::string &fromAccount,
                               const std::string &toAccount,
                               std::int64_t amountInPaise,
                               Transaction::TransactionType type,
                               const std::string &reason);

  std::int64_t getTodayTransferTotal(const std::string &accountNumber) const;

  bool hasRecentDuplicate(const std::string &fromAccount,
                          const std::string &toAccount,
                          std::int64_t amountInPaise,
                          Transaction::TransactionType type,
                          std::int64_t windowSeconds = 10) const;

  AuditReport auditLedger() const;
};
