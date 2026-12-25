
#include "../include/Account.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

bool isBlank(const std::string &value) {
  return std::all_of(value.begin(), value.end(),
                     [](unsigned char ch) { return std::isspace(ch); });
}

// Basic phone number validation
bool isValidPhoneNumber(const std::string &phoneNumber) {
  int digitCount = 0;

  for (unsigned char ch : phoneNumber) {
    if (std::isdigit(ch)) {
      ++digitCount;
    } else if (ch != '+' && ch != '-' && ch != ' ' && ch != '(' && ch != ')') {
      return false;
    }
  }

  return digitCount >= 10 && digitCount <= 15;
}

// Basic email validation
bool isValidEmail(const std::string &email) {
  const std::size_t atPosition = email.find('@');

  if (atPosition == std::string::npos || atPosition == 0 ||
      atPosition == email.length() - 1) {
    return false;
  }

  const std::size_t dotPosition = email.find('.', atPosition);

  return dotPosition != std::string::npos && dotPosition > atPosition + 1 &&
         dotPosition < email.length() - 1;
}

BankAccount::BankAccount(std::string accountHolderName,
                         std::string accountNumber,
                         std::int64_t initialBalanceInPaise,
                         std::string phoneNumber, std::string emailAddress,
                         std::string address)
    : balanceInPaise(initialBalanceInPaise),
      accountNumber(std::move(accountNumber)),
      accountHolderName(std::move(accountHolderName)),
      phoneNumber(std::move(phoneNumber)),
      emailAddress(std::move(emailAddress)), address(std::move(address)) {

  if (initialBalanceInPaise < 0) {
    throw std::invalid_argument("Initial balance cannot be negative");
  }

  if (isBlank(this->accountHolderName)) {
    throw std::invalid_argument("Account holder name cannot be empty");
  }

  if (isBlank(this->accountNumber)) {
    throw std::invalid_argument("Account number cannot be empty");
  }

  if (!isValidPhoneNumber(this->phoneNumber)) {
    throw std::invalid_argument("Invalid phone number");
  }

  if (!isValidEmail(this->emailAddress)) {
    throw std::invalid_argument("Invalid email address");
  }

  if (isBlank(this->address)) {
    throw std::invalid_argument("Address cannot be empty");
  }
}

void BankAccount::deposit(std::int64_t amountInPaise) {
  if (amountInPaise <= 0) {
    throw std::invalid_argument("Deposit amount must be positive");
  }

  if (amountInPaise >
      std::numeric_limits<std::int64_t>::max() - balanceInPaise) {
    throw std::overflow_error("Balance overflow");
  }

  balanceInPaise += amountInPaise;
}

void BankAccount::withdraw(std::int64_t amountInPaise) {
  if (amountInPaise <= 0) {
    throw std::invalid_argument("Withdraw amount must be positive");
  }

  if (amountInPaise > balanceInPaise) {
    throw std::runtime_error("Insufficient balance");
  }

  balanceInPaise -= amountInPaise;
}

void BankAccount::transferTo(BankAccount &recipient,
                             std::int64_t amountInPaise) {
  if (amountInPaise <= 0) {
    throw std::invalid_argument("Transfer amount must be positive");
  }

  if (this == &recipient) {
    throw std::invalid_argument("Cannot transfer to the same account");
  }

  if (balanceInPaise < amountInPaise) {
    throw std::runtime_error("Insufficient balance");
  }

  const std::int64_t maxBalance = std::numeric_limits<std::int64_t>::max();

  if (recipient.balanceInPaise > maxBalance - amountInPaise) {
    throw std::overflow_error("Recipient balance overflow");
  }

  const std::int64_t newSenderBalance = balanceInPaise - amountInPaise;

  const std::int64_t newRecipientBalance =
      recipient.balanceInPaise + amountInPaise;

  balanceInPaise = newSenderBalance;
  recipient.balanceInPaise = newRecipientBalance;
}

// Update all customer details together
void BankAccount::updateAccountDetails(std::string accountHolderName,
                                       std::string phoneNumber,
                                       std::string emailAddress,
                                       std::string address) {
  // Validate everything before changing anything

  if (isBlank(accountHolderName)) {
    throw std::invalid_argument("Account holder name cannot be empty");
  }

  if (!isValidPhoneNumber(phoneNumber)) {
    throw std::invalid_argument("Invalid phone number");
  }

  if (!isValidEmail(emailAddress)) {
    throw std::invalid_argument("Invalid email address");
  }

  if (isBlank(address)) {
    throw std::invalid_argument("Address cannot be empty");
  }

  // Update only after all validations pass
  this->accountHolderName = std::move(accountHolderName);
  this->phoneNumber = std::move(phoneNumber);
  this->emailAddress = std::move(emailAddress);
  this->address = std::move(address);
}

std::int64_t BankAccount::getBalance() const { return balanceInPaise; }

const std::string &BankAccount::getAccountNumber() const {
  return accountNumber;
}

const std::string &BankAccount::getAccountHolderName() const {
  return accountHolderName;
}

const std::string &BankAccount::getPhoneNumber() const { return phoneNumber; }

const std::string &BankAccount::getEmailAddress() const { return emailAddress; }

const std::string &BankAccount::getAddress() const { return address; }
