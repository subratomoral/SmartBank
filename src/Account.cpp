
#include "../include/Account.h"
#include "../include/Security.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

bool isBlank(const std::string &value) {
  return std::all_of(value.begin(), value.end(),
                     [](unsigned char ch) { return std::isspace(ch); });
}

// Phone number validation
bool isValidPhoneNumber(const std::string &phoneNumber) {
  int digitCount = 0;
  bool inParen = false;
  bool hasDigitsInParen = false;
  bool prevWasDash = false;

  for (std::size_t i = 0; i < phoneNumber.size(); ++i) {
    const unsigned char ch = static_cast<unsigned char>(phoneNumber[i]);

    if (std::isdigit(ch)) {
      ++digitCount;
      prevWasDash = false;
      if (inParen) {
        hasDigitsInParen = true;
      }
    } else if (ch == '+') {
      if (i != 0) {
        return false;
      }
      prevWasDash = false;
    } else if (ch == '-') {
      if (i == 0 || i + 1 == phoneNumber.size() || prevWasDash) {
        return false;
      }
      prevWasDash = true;
    } else if (ch == '(') {
      if (inParen) {
        return false;
      }
      inParen = true;
      hasDigitsInParen = false;
      prevWasDash = false;
    } else if (ch == ')') {
      if (!inParen || !hasDigitsInParen) {
        return false;
      }
      inParen = false;
      prevWasDash = false;
    } else if (ch == ' ') {
      prevWasDash = false;
    } else {
      return false;
    }
  }

  return !inParen && digitCount >= 10 && digitCount <= 15;
}

// Email validation
bool isValidEmail(const std::string &email) {
  if (email.empty()) {
    return false;
  }

  std::size_t atPosition = std::string::npos;
  for (std::size_t i = 0; i < email.size(); ++i) {
    const unsigned char ch = static_cast<unsigned char>(email[i]);
    if (std::isspace(ch)) {
      return false;
    }
    if (ch == '@') {
      if (atPosition != std::string::npos) {
        return false;
      }
      atPosition = i;
    }
  }

  if (atPosition == std::string::npos || atPosition == 0 ||
      atPosition == email.size() - 1) {
    return false;
  }

  const std::string_view local(email.data(), atPosition);
  const std::string_view domain(email.data() + atPosition + 1,
                                email.size() - atPosition - 1);

  if (local.front() == '.' || local.back() == '.' ||
      local.find("..") != std::string_view::npos) {
    return false;
  }

  if (domain.front() == '.' || domain.back() == '.' ||
      domain.find('.') == std::string_view::npos ||
      domain.find("..") != std::string_view::npos) {
    return false;
  }

  std::size_t labelStart = 0;
  while (labelStart < domain.size()) {
    const std::size_t dotPos = domain.find('.', labelStart);
    const std::size_t labelEnd =
        dotPos == std::string_view::npos ? domain.size() : dotPos;
    const std::string_view label =
        domain.substr(labelStart, labelEnd - labelStart);

    if (label.empty() || label.front() == '-' || label.back() == '-') {
      return false;
    }
    for (char rawCh : label) {
      const unsigned char ch = static_cast<unsigned char>(rawCh);
      if (!std::isalnum(ch) && ch != '-') {
        return false;
      }
    }
    if (dotPos == std::string_view::npos) {
      break;
    }
    labelStart = dotPos + 1;
  }

  return true;
}

BankAccount::BankAccount(std::string accountHolderName,
                         std::string accountNumber,
                         std::int64_t initialBalanceInPaise,
                         std::string phoneNumber, std::string emailAddress,
                         std::string address, AccountStatus status,
                         std::string pinSalt, std::string pinHash,
                         int failedPinAttempts)
    : balanceInPaise(initialBalanceInPaise),
      accountNumber(std::move(accountNumber)),
      accountHolderName(std::move(accountHolderName)),
      phoneNumber(std::move(phoneNumber)),
      emailAddress(std::move(emailAddress)), address(std::move(address)),
      status(status), pinSalt(std::move(pinSalt)), pinHash(std::move(pinHash)),
      failedPinAttempts(failedPinAttempts) {

  if (initialBalanceInPaise < 0) {
    throw std::invalid_argument("Initial balance cannot be negative");
  }

  if (status != AccountStatus::Active && status != AccountStatus::Closed &&
      status != AccountStatus::Frozen) {
    throw std::invalid_argument("Invalid account status");
  }

  if (status == AccountStatus::Closed && initialBalanceInPaise != 0) {
    throw std::invalid_argument("Closed account must have zero balance");
  }

  if (this->pinSalt.empty() != this->pinHash.empty()) {
    throw std::invalid_argument("Invalid PIN credentials in account record");
  }

  if (this->failedPinAttempts < 0 ||
      this->failedPinAttempts > Security::kMaxFailedPinAttempts) {
    throw std::invalid_argument("Invalid failed PIN attempt count");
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
  if (status == AccountStatus::Closed) {
    throw std::runtime_error("Cannot deposit into a closed account");
  }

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
  if (status == AccountStatus::Closed) {
    throw std::runtime_error("Cannot withdraw from a closed account");
  }

  if (status == AccountStatus::Frozen) {
    throw std::runtime_error(
        "Account is frozen. Unfreeze it before withdrawing.");
  }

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
  if (status == AccountStatus::Closed) {
    throw std::runtime_error("Sender account is closed");
  }

  if (status == AccountStatus::Frozen) {
    throw std::runtime_error("Sender account is frozen");
  }

  if (recipient.status == AccountStatus::Closed) {
    throw std::runtime_error("Recipient account is closed");
  }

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
void BankAccount::updateAccountDetails(std::string newAccountHolderName,
                                       std::string newPhoneNumber,
                                       std::string newEmailAddress,
                                       std::string newAddress) {
  // Validate everything before changing anything
  if (status == AccountStatus::Closed) {
    throw std::runtime_error("Cannot update a closed account");
  }

  if (status == AccountStatus::Frozen) {
    throw std::runtime_error("Cannot update a frozen account");
  }

  if (isBlank(newAccountHolderName)) {
    throw std::invalid_argument("Account holder name cannot be empty");
  }

  if (!isValidPhoneNumber(newPhoneNumber)) {
    throw std::invalid_argument("Invalid phone number");
  }

  if (!isValidEmail(newEmailAddress)) {
    throw std::invalid_argument("Invalid email address");
  }

  if (isBlank(newAddress)) {
    throw std::invalid_argument("Address cannot be empty");
  }

  // Update only after all validations pass
  accountHolderName = std::move(newAccountHolderName);
  phoneNumber = std::move(newPhoneNumber);
  emailAddress = std::move(newEmailAddress);
  address = std::move(newAddress);
}

void BankAccount::close() {
  if (status == AccountStatus::Closed) {
    throw std::runtime_error("Account is already closed");
  }

  if (status == AccountStatus::Frozen) {
    throw std::runtime_error(
        "Cannot close a frozen account. Unfreeze it first.");
  }

  if (balanceInPaise != 0) {
    throw std::runtime_error(
        "Account has remaining balance. Transfer funds before closing.");
  }

  status = AccountStatus::Closed;
}

void BankAccount::freeze() {
  if (status == AccountStatus::Closed) {
    throw std::runtime_error("Cannot freeze a closed account");
  }
  if (status == AccountStatus::Frozen) {
    throw std::runtime_error("Account is already frozen");
  }
  status = AccountStatus::Frozen;
}

void BankAccount::unfreeze() {
  if (status == AccountStatus::Closed) {
    throw std::runtime_error("Cannot unfreeze a closed account");
  }
  if (status == AccountStatus::Active) {
    throw std::runtime_error("Account is already active");
  }
  status = AccountStatus::Active;
  failedPinAttempts = 0;
}

bool BankAccount::isActive() const { return status == AccountStatus::Active; }

bool BankAccount::isFrozen() const { return status == AccountStatus::Frozen; }

BankAccount::AccountStatus BankAccount::getStatus() const { return status; }

bool BankAccount::hasPin() const {
  return !pinSalt.empty() && !pinHash.empty();
}

void BankAccount::setPin(const std::string &pin) {
  if (status == AccountStatus::Closed) {
    throw std::runtime_error("Cannot set PIN on a closed account");
  }
  if (!Security::isValidPinFormat(pin)) {
    throw std::invalid_argument("PIN must be 4 to 6 digits");
  }
  pinSalt = Security::generateSaltHex();
  pinHash = Security::hashPin(pin, pinSalt);
  failedPinAttempts = 0;
}

bool BankAccount::verifyPin(const std::string &pin) {
  if (!hasPin()) {
    return false;
  }
  if (Security::verifyPin(pin, pinSalt, pinHash)) {
    failedPinAttempts = 0;
    return true;
  }
  if (failedPinAttempts < Security::kMaxFailedPinAttempts) {
    ++failedPinAttempts;
  }
  if (failedPinAttempts >= Security::kMaxFailedPinAttempts &&
      status == AccountStatus::Active) {
    status = AccountStatus::Frozen;
  }
  return false;
}

const std::string &BankAccount::getPinSalt() const { return pinSalt; }

const std::string &BankAccount::getPinHash() const { return pinHash; }

int BankAccount::getFailedPinAttempts() const { return failedPinAttempts; }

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
