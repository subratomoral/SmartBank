
#include "../include/FileStorage.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_set>
#include <utility>
#include <vector>

// Save all account details
void FileStorage::saveAccounts(const Bank &bank, const std::string &filepath) {
  // 1. Create temporary file path
  const std::string tempPath = filepath + ".tmp";

  // 2. Open temporary file
  std::ofstream file(tempPath, std::ios::out | std::ios::trunc);

  if (!file.is_open()) {
    throw std::runtime_error("Unable to open temporary file");
  }

  // 3. Write all account records
  for (const BankAccount &account : bank.accounts) {
    file << account.getAccountNumber() << '|'
         << std::quoted(account.getAccountHolderName()) << '|'
         << std::quoted(account.getPhoneNumber()) << '|'
         << std::quoted(account.getEmailAddress()) << '|'
         << std::quoted(account.getAddress()) << '|' << account.getBalance()
         << '\n';
  }

  // 4. Flush buffered data
  file.flush();

  if (!file.good()) {
    file.close();

    std::error_code cleanupError;
    std::filesystem::remove(tempPath, cleanupError);

    throw std::runtime_error("Failed to write temporary file");
  }

  // 5. Close temporary file
  file.close();

  if (file.fail()) {
    std::error_code cleanupError;
    std::filesystem::remove(tempPath, cleanupError);

    throw std::runtime_error("Failed to close temporary file");
  }

  // 6. Replace original file
  std::error_code error;

  std::filesystem::rename(tempPath, filepath, error);

  if (error) {
    std::error_code cleanupError;
    std::filesystem::remove(tempPath, cleanupError);

    throw std::runtime_error("Unable to replace account file: " +
                             error.message());
  }
}

// Load all account details
void FileStorage::loadAccounts(Bank &bank, const std::string &filepath) {
  // 1. Open account file
  std::ifstream file(filepath);

  if (!file.is_open()) {
    throw std::runtime_error("Unable to open account file");
  }

  // 2. Temporary storage
  std::vector<BankAccount> loadedAccounts;

  std::unordered_set<std::string> accountNumbers;

  std::string line;

  // 3. Read records line by line
  while (std::getline(file, line)) {

    if (line.empty()) {
      continue;
    }

    std::stringstream row(line);

    std::string accountNumber;
    std::string accountHolderName;
    std::string phoneNumber;
    std::string emailAddress;
    std::string address;

    std::int64_t balanceInPaise;

    // 4. Read account number
    if (!std::getline(row, accountNumber, '|')) {
      throw std::runtime_error("Invalid account number");
    }

    // 5. Check duplicate account number
    if (!accountNumbers.insert(accountNumber).second) {
      throw std::runtime_error("Duplicate account number found");
    }

    char separator;

    // 6. Read account holder name
    if (!(row >> std::quoted(accountHolderName) >> separator) ||
        separator != '|') {
      throw std::runtime_error("Invalid account holder name");
    }

    // 7. Read phone number
    if (!(row >> std::quoted(phoneNumber) >> separator) || separator != '|') {
      throw std::runtime_error("Invalid phone number");
    }

    // 8. Read email address
    if (!(row >> std::quoted(emailAddress) >> separator) || separator != '|') {
      throw std::runtime_error("Invalid email address");
    }

    // 9. Read address
    if (!(row >> std::quoted(address) >> separator) || separator != '|') {
      throw std::runtime_error("Invalid address");
    }

    // 10. Read balance
    if (!(row >> balanceInPaise)) {
      throw std::runtime_error("Invalid account balance");
    }

    // 11. Check unexpected extra data
    row >> std::ws;

    if (!row.eof()) {
      throw std::runtime_error("Unexpected extra data in account record");
    }

    // 12. Create account object
    // Constructor also validates customer details and balance
    loadedAccounts.emplace_back(accountHolderName, accountNumber,
                                balanceInPaise, phoneNumber, emailAddress,
                                address);
  }

  // 13. Check file reading errors
  if (file.bad()) {
    throw std::runtime_error("Error while reading accounts file");
  }

  // 14. Replace bank accounts only after all records are valid
  bank.accounts = std::move(loadedAccounts);
}
