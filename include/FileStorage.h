#pragma once

#include "Bank.h"

#include <string>
#include <vector>

class FileStorage {
public:
  static void
  saveAccounts(const Bank &bank,
               const std::string &filepath = "storage/accounts.txt");
  static void
  loadAccounts(Bank &bank,
               const std::string &filepath = "storage/accounts.txt");
  static void
  saveTransactions(const Bank &bank,
                   const std::string &filepath = "storage/transactions.txt");
  static void
  loadTransactions(Bank &bank,
                   const std::string &filepath = "storage/transactions.txt");

  // Write-Ahead Log helpers for crash-safe persistence
  static void
  saveAllWithWal(const Bank &bank, const std::string &walTxId,
                 const std::string &operationLabel,
                 const std::string &accountsPath = "storage/accounts.txt",
                 const std::string &transactionsPath = "storage/transactions.txt",
                 const std::string &walPath = "storage/wal.log");
  static std::vector<std::string>
  findUncommittedWalEntries(const std::string &walPath = "storage/wal.log");
  static void clearWal(const std::string &walPath = "storage/wal.log");
};
