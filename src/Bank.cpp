#include "../include/Bank.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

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
      std::uint32_t existingSequence =
          static_cast<std::uint32_t>(std::stoul(existingNumber.substr(6)));

      sequenceNumber = std::max(sequenceNumber, existingSequence + 1);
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

  account.deposit(amountInPaise);
}

void Bank::withdrawFromAccount(const std::string &accountNumber,
                               std::int64_t amountInPaise) {
  if (isAccountNumberEmpty(accountNumber)) {
    throw std::invalid_argument("Account number can't be empty");
  }
  BankAccount &account = findAccount(accountNumber);
  account.withdraw(amountInPaise);
}
std::size_t Bank::getAccountCount() const { return accounts.size(); }

void Bank::closeAccount(const std::string &accountNumber,
                        const std::string &accountHolderName) {

  const BankAccount &account = findAccount(accountNumber);
  if (account.getAccountHolderName() != accountHolderName) {
    throw std::runtime_error("Account Ownership verified failed");
  } else {
    std::int64_t balanceInPaise = account.getBalance();
    if (balanceInPaise != 0) {
      throw std::runtime_error(
          "Account has remaining balance. Transfer funds before closing.");
    }
    removeAccount(accountNumber);
  }
}

void Bank::removeAccount(const std::string &accountNumber) {
  auto data = std::find_if(accounts.begin(), accounts.end(),
                           [&accountNumber](const BankAccount &account) {
                             return account.getAccountNumber() == accountNumber;
                           });

  if (data == accounts.end()) {
    throw std::out_of_range("Account not found");
  }
  accounts.erase(data);
}

void Bank::transferFunds(const std::string &fromAccountNumber,
                         const std::string &toAccountNumber,
                         std::int64_t amountInPaise) {
  if (fromAccountNumber.empty() || toAccountNumber.empty()) {
    throw std::invalid_argument("Account number cannot be empty");
  }

  if (fromAccountNumber == toAccountNumber) {
    throw std::invalid_argument("Cannot transfer to the same account");
  }

  BankAccount &sender = findAccount(fromAccountNumber);
  BankAccount &recipient = findAccount(toAccountNumber);

  sender.transferTo(recipient, amountInPaise);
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
