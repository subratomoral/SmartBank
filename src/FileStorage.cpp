
#include "../include/FileStorage.h"

#include <charconv>
#include <cstdint>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unistd.h>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

void appendWalLine(const std::string &walPath, const std::string &line) {
  const int fd =
      ::open(walPath.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0600);
  if (fd < 0) {
    throw std::runtime_error("Unable to open write-ahead log");
  }

  const std::string payload = line + '\n';
  std::size_t written = 0;
  while (written < payload.size()) {
    const ssize_t n =
        ::write(fd, payload.data() + written, payload.size() - written);
    if (n <= 0) {
      ::close(fd);
      throw std::runtime_error("Failed to write to write-ahead log");
    }
    written += static_cast<std::size_t>(n);
  }

  if (::fsync(fd) != 0) {
    ::close(fd);
    throw std::runtime_error("Failed to sync write-ahead log");
  }

  ::close(fd);
}

} // namespace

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
         << '|' << static_cast<int>(account.getStatus()) << '|'
         << std::quoted(account.getPinSalt()) << '|'
         << std::quoted(account.getPinHash()) << '|'
         << account.getFailedPinAttempts() << '\n';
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
  std::error_code statusError;
  if (!std::filesystem::exists(filepath, statusError)) {
    if (statusError) {
      throw std::runtime_error("Unable to check account file: " +
                               statusError.message());
    }
    throw std::runtime_error("Unable to open account file");
  }

  if (!std::filesystem::is_regular_file(filepath, statusError) || statusError) {
    throw std::runtime_error("Account storage path is not a regular file");
  }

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

    // 11. Read optional account status (0=Active, 1=Closed, 2=Frozen) and
    // optional PIN fields (backward-compatible with 6-field and 7-field files)
    BankAccount::AccountStatus status = BankAccount::AccountStatus::Active;
    std::string pinSalt;
    std::string pinHash;
    int failedPinAttempts = 0;

    row >> std::ws;
    if (!row.eof()) {
      if (!(row >> separator) || separator != '|') {
        throw std::runtime_error("Unexpected extra data in account record");
      }

      int statusValue;
      if (!(row >> statusValue) || statusValue < 0 || statusValue > 2) {
        throw std::runtime_error("Invalid account status");
      }

      status = static_cast<BankAccount::AccountStatus>(statusValue);

      row >> std::ws;
      if (!row.eof()) {
        if (!(row >> separator) || separator != '|') {
          throw std::runtime_error("Unexpected extra data in account record");
        }
        if (!(row >> std::quoted(pinSalt) >> separator) || separator != '|') {
          throw std::runtime_error("Invalid PIN salt");
        }
        if (!(row >> std::quoted(pinHash) >> separator) || separator != '|') {
          throw std::runtime_error("Invalid PIN hash");
        }
        if (!(row >> failedPinAttempts)) {
          throw std::runtime_error("Invalid failed PIN attempt count");
        }

        row >> std::ws;
        if (!row.eof()) {
          throw std::runtime_error("Unexpected extra data in account record");
        }
      }
    }

    // 12. Create account object
    // Constructor also validates customer details, balance, status, and PIN
    loadedAccounts.emplace_back(accountHolderName, accountNumber,
                                balanceInPaise, phoneNumber, emailAddress,
                                address, status, pinSalt, pinHash,
                                failedPinAttempts);
  }

  // 13. Check file reading errors
  if (file.bad()) {
    throw std::runtime_error("Error while reading accounts file");
  }

  // 14. Replace bank accounts only after all records are valid
  bank.accounts = std::move(loadedAccounts);
}

void FileStorage::saveTransactions(const Bank &bank,
                                   const std::string &filepath) {

  const std::string tempPath = filepath + ".tmp";

  std::ofstream file(tempPath, std::ios::out | std::ios::trunc);

  if (!file.is_open()) {
    throw std::runtime_error("Unable to open temporary transaction file");
  }

  for (const Transaction &transaction : bank.transactions) {

    file << transaction.getTransactionId() << '|'
         << transaction.getAmountInPaise() << '|'
         << std::quoted(transaction.getTimestamp()) << '|'
         << std::quoted(transaction.getFromAccount()) << '|'
         << std::quoted(transaction.getToAccount()) << '|'
         << static_cast<int>(transaction.getType()) << '|'
         << static_cast<int>(transaction.getStatus()) << '|'
         << std::quoted(transaction.getRefTransactionId()) << '|'
         << std::quoted(transaction.getNote()) << '\n';
  }

  file.flush();

  if (!file.good()) {
    file.close();

    std::error_code cleanupError;
    std::filesystem::remove(tempPath, cleanupError);

    throw std::runtime_error("Failed to write transaction file");
  }

  file.close();

  if (file.fail()) {
    std::error_code cleanupError;
    std::filesystem::remove(tempPath, cleanupError);

    throw std::runtime_error("Failed to close transaction file");
  }

  std::error_code error;

  std::filesystem::rename(tempPath, filepath, error);

  if (error) {
    std::error_code cleanupError;
    std::filesystem::remove(tempPath, cleanupError);

    throw std::runtime_error("Unable to replace transaction file: " +
                             error.message());
  }
}

void FileStorage::loadTransactions(Bank &bank, const std::string &filepath) {

  // 1. Check whether transaction file exists
  std::error_code existsError;

  bool fileExists = std::filesystem::exists(filepath, existsError);

  if (existsError) {
    throw std::runtime_error("Unable to check transaction file: " +
                             existsError.message());
  }

  if (!fileExists) {
    bank.transactions.clear();
    bank.nextTransactionNumber = 1;
    return;
  }

  std::error_code fileTypeError;
  if (!std::filesystem::is_regular_file(filepath, fileTypeError) ||
      fileTypeError) {
    throw std::runtime_error("Transaction storage path is not a regular file");
  }

  // 2. Open transaction file
  std::ifstream file(filepath);

  if (!file.is_open()) {
    throw std::runtime_error("Unable to open transaction file");
  }

  // 3. Temporary storage
  std::vector<Transaction> loadedTransactions;

  std::unordered_set<std::string> transactionIds;

  std::string line;
  std::uint64_t nextId = 1;
  // 4. Read records line by line
  while (std::getline(file, line)) {

    if (line.empty()) {
      continue;
    }

    std::stringstream row(line);

    std::string transactionId;
    std::string timestamp;
    std::string fromAccount;
    std::string toAccount;

    std::int64_t amountInPaise;

    Transaction::TransactionType type;

    char separator;

    // 5. Read transaction ID
    if (!std::getline(row, transactionId, '|') || transactionId.empty()) {

      throw std::runtime_error("Invalid transaction ID");
    }

    // 6. Check duplicate transaction ID
    if (!transactionIds.insert(transactionId).second) {
      throw std::runtime_error("Duplicate transaction ID found");
    }

    // 7. Read amount
    if (!(row >> amountInPaise >> separator) || separator != '|') {

      throw std::runtime_error("Invalid transaction amount");
    }

    // 8. Read timestamp
    if (!(row >> std::quoted(timestamp) >> separator) || separator != '|') {

      throw std::runtime_error("Invalid transaction timestamp");
    }

    // 9. Read sender account
    if (!(row >> std::quoted(fromAccount) >> separator) || separator != '|') {

      throw std::runtime_error("Invalid sender account");
    }

    // 10. Read receiver account
    if (!(row >> std::quoted(toAccount) >> separator) || separator != '|') {

      throw std::runtime_error("Invalid receiver account");
    }

    // 11. Read transaction type
    int typeValue;

    if (!(row >> typeValue)) {
      throw std::runtime_error("Invalid transaction type");
    }

    if (typeValue < 0 || typeValue > 3) {
      throw std::runtime_error("Unknown transaction type");
    }

    type = static_cast<Transaction::TransactionType>(typeValue);

    // 12. Read optional lifecycle metadata (backward-compatible with 6-field
    // files)
    Transaction::TransactionStatus txStatus =
        Transaction::TransactionStatus::Committed;
    std::string refTransactionId;
    std::string note;

    row >> std::ws;
    if (!row.eof()) {
      if (!(row >> separator) || separator != '|') {
        throw std::runtime_error("Unexpected extra data in transaction record");
      }

      int txStatusValue;
      if (!(row >> txStatusValue) || txStatusValue < 0 || txStatusValue > 2) {
        throw std::runtime_error("Invalid transaction status");
      }
      txStatus = static_cast<Transaction::TransactionStatus>(txStatusValue);

      if (!(row >> separator) || separator != '|') {
        throw std::runtime_error("Invalid transaction reference separator");
      }
      if (!(row >> std::quoted(refTransactionId) >> separator) ||
          separator != '|') {
        throw std::runtime_error("Invalid transaction reference ID");
      }
      if (!(row >> std::quoted(note))) {
        throw std::runtime_error("Invalid transaction note");
      }

      row >> std::ws;
      if (!row.eof()) {
        throw std::runtime_error("Unexpected extra data in transaction record");
      }
    }

    // 13. Create transaction object
    // Constructor validates transaction fields
    // Parse numeric suffix of "TXN<number>" safely (no exceptions, no alloc)
    if (transactionId.size() > 3 && transactionId.compare(0, 3, "TXN") == 0) {
      const char *begin = transactionId.data() + 3;
      const char *end = transactionId.data() + transactionId.size();
      std::uint64_t idNum = 0;

      auto [ptr, ec] = std::from_chars(begin, end, idNum);
      if (ec == std::errc{} && ptr == end && idNum >= nextId) {
        if (idNum == std::numeric_limits<std::uint64_t>::max()) {
          throw std::overflow_error("Transaction ID limit reached");
        }
        nextId = idNum + 1;
      }
    }
    loadedTransactions.emplace_back(transactionId, amountInPaise, timestamp,
                                    fromAccount, toAccount, type, txStatus,
                                    refTransactionId, note);
  }

  // 14. Check file reading errors
  if (file.bad()) {
    throw std::runtime_error("Error while reading transaction file");
  }

  // 15. Commit only after every record is valid
  bank.transactions = std::move(loadedTransactions);
  bank.nextTransactionNumber = nextId;
}

void FileStorage::saveAllWithWal(const Bank &bank, const std::string &walTxId,
                                 const std::string &operationLabel,
                                 const std::string &accountsPath,
                                 const std::string &transactionsPath,
                                 const std::string &walPath) {
  appendWalLine(walPath, "PENDING|" + walTxId + "|" + operationLabel);
  saveAccounts(bank, accountsPath);
  saveTransactions(bank, transactionsPath);
  appendWalLine(walPath, "COMMITTED|" + walTxId);
  clearWal(walPath);
}

std::vector<std::string>
FileStorage::findUncommittedWalEntries(const std::string &walPath) {
  std::error_code existsError;
  if (!std::filesystem::exists(walPath, existsError) || existsError) {
    return {};
  }
  if (!std::filesystem::is_regular_file(walPath, existsError) || existsError) {
    return {};
  }

  std::ifstream file(walPath);
  if (!file.is_open()) {
    return {};
  }

  std::vector<std::pair<std::string, std::string>> pending;
  std::unordered_set<std::string> committed;
  std::string line;

  while (std::getline(file, line)) {
    if (line.empty()) {
      continue;
    }
    const std::size_t firstPipe = line.find('|');
    if (firstPipe == std::string::npos) {
      continue;
    }
    const std::string state = line.substr(0, firstPipe);
    const std::string rest = line.substr(firstPipe + 1);
    const std::size_t secondPipe = rest.find('|');
    const std::string txId =
        secondPipe == std::string::npos ? rest : rest.substr(0, secondPipe);

    if (state == "PENDING") {
      pending.emplace_back(txId, line);
    } else if (state == "COMMITTED") {
      committed.insert(txId);
    }
  }

  std::vector<std::string> uncommitted;
  for (const auto &[txId, rawLine] : pending) {
    if (committed.find(txId) == committed.end()) {
      uncommitted.push_back(rawLine);
    }
  }
  return uncommitted;
}

void FileStorage::clearWal(const std::string &walPath) {
  std::error_code error;
  std::filesystem::remove(walPath, error);
}
