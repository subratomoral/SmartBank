#pragma once

#include "Bank.h"

#include <string>

class FileStorage {
public:
  static void
  saveAccounts(const Bank &bank,
               const std::string &filepath = "storage/accounts.txt");
  static void
  loadAccounts(Bank &bank,
               const std::string &filepath = "storage/accounts.txt");
};
