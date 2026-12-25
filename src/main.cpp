#include "../include/Bank.h"
#include "../include/FileStorage.h"
#include "../include/Security.h"

#include <cctype>
#include <charconv>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <termios.h>
#include <unistd.h>

bool parseMenuChoice(const std::string &rawInput, int &choice) {
  std::size_t start = 0;
  std::size_t end = rawInput.size();

  while (start < end &&
         std::isspace(static_cast<unsigned char>(rawInput[start]))) {
    ++start;
  }
  while (end > start &&
         std::isspace(static_cast<unsigned char>(rawInput[end - 1]))) {
    --end;
  }

  if (start == end) {
    return false;
  }

  int parsed = -1;
  const char *begin = rawInput.data() + start;
  const char *finish = rawInput.data() + end;
  auto [ptr, ec] = std::from_chars(begin, finish, parsed);
  if (ec != std::errc{} || ptr != finish) {
    return false;
  }

  choice = parsed;
  return true;
}

std::int64_t parseRupeesToPaise(const std::string &rawInput) {
  std::size_t start = 0;
  std::size_t end = rawInput.size();

  while (start < end &&
         std::isspace(static_cast<unsigned char>(rawInput[start]))) {
    ++start;
  }
  while (end > start &&
         std::isspace(static_cast<unsigned char>(rawInput[end - 1]))) {
    --end;
  }

  if (start == end) {
    throw std::invalid_argument("Amount cannot be empty.");
  }

  std::string_view input(rawInput.data() + start, end - start);

  if (input.front() == '-') {
    throw std::invalid_argument("Amount cannot be negative.");
  }

  const std::size_t dotPos = input.find('.');
  if (dotPos != std::string_view::npos &&
      input.find('.', dotPos + 1) != std::string_view::npos) {
    throw std::invalid_argument("Invalid amount format.");
  }

  const std::string_view rupeesPart =
      dotPos == std::string_view::npos ? input : input.substr(0, dotPos);
  const std::string_view paisePart = dotPos == std::string_view::npos
                                         ? std::string_view{}
                                         : input.substr(dotPos + 1);

  if (rupeesPart.empty()) {
    throw std::invalid_argument("Invalid amount format.");
  }

  for (char ch : rupeesPart) {
    if (ch < '0' || ch > '9') {
      throw std::invalid_argument("Invalid amount format.");
    }
  }

  std::int64_t rupees = 0;
  auto [ptr, ec] = std::from_chars(
      rupeesPart.data(), rupeesPart.data() + rupeesPart.size(), rupees);
  if (ec == std::errc::result_out_of_range) {
    throw std::overflow_error("Amount is too large.");
  }
  if (ec != std::errc{} || ptr != rupeesPart.data() + rupeesPart.size()) {
    throw std::invalid_argument("Invalid amount format.");
  }

  std::int64_t paise = 0;
  if (dotPos != std::string_view::npos) {
    if (paisePart.empty()) {
      throw std::invalid_argument("Invalid amount format.");
    }
    if (paisePart.size() > 2) {
      throw std::invalid_argument("Amount can have at most 2 decimal places.");
    }
    for (char ch : paisePart) {
      if (ch < '0' || ch > '9') {
        throw std::invalid_argument("Invalid amount format.");
      }
    }
    paise = (paisePart[0] - '0') * 10;
    if (paisePart.size() == 2) {
      paise += (paisePart[1] - '0');
    }
  }

  constexpr std::int64_t maxPaise = std::numeric_limits<std::int64_t>::max();
  if (rupees > (maxPaise - paise) / 100) {
    throw std::overflow_error("Amount is too large.");
  }

  return rupees * 100 + paise;
}

std::int64_t readAmountInPaise(const char *prompt, const char *errorMessage) {
  std::string input;
  std::cout << prompt;
  if (!std::getline(std::cin, input)) {
    throw std::invalid_argument(errorMessage);
  }
  return parseRupeesToPaise(input);
}

std::string formatAmount(std::int64_t amountInPaise) {
  const std::uint64_t absAmount =
      amountInPaise < 0 ? static_cast<std::uint64_t>(-(amountInPaise + 1)) + 1
                        : static_cast<std::uint64_t>(amountInPaise);
  const std::string digits = std::to_string(absAmount / 100);
  const std::uint64_t paise = absAmount % 100;

  std::string grouped;
  if (digits.size() <= 3) {
    grouped = digits;
  } else {
    const std::size_t prefixLen = digits.size() - 3;
    const std::size_t firstGroup = (prefixLen % 2 == 0) ? 2 : 1;
    grouped.reserve(digits.size() + (prefixLen + 1) / 2);

    std::size_t pos = 0;
    grouped.append(digits, pos, firstGroup);
    pos += firstGroup;
    while (pos < prefixLen) {
      grouped.push_back(',');
      grouped.append(digits, pos, 2);
      pos += 2;
    }
    grouped.push_back(',');
    grouped.append(digits, prefixLen, 3);
  }

  std::ostringstream out;
  if (amountInPaise < 0) {
    out << '-';
  }
  out << grouped << '.' << std::setw(2) << std::setfill('0') << paise;
  return out.str();
}

bool confirmAction(const char *prompt) {
  std::string response;
  std::cout << prompt;
  if (!std::getline(std::cin, response)) {
    return false;
  }

  std::size_t start = 0;
  std::size_t end = response.size();
  while (start < end &&
         std::isspace(static_cast<unsigned char>(response[start]))) {
    ++start;
  }
  while (end > start &&
         std::isspace(static_cast<unsigned char>(response[end - 1]))) {
    --end;
  }

  std::string_view trimmed(response.data() + start, end - start);
  return trimmed == "y" || trimmed == "Y" || trimmed == "yes" ||
         trimmed == "YES" || trimmed == "Yes";
}

void displayAuditReport(const AuditReport &report) {
  std::cout << "\n========= LEDGER AUDIT =========\n";
  std::cout << "Accounts checked     : " << report.accountsChecked << '\n';
  std::cout << "Transactions checked : " << report.transactionsChecked << '\n';

  if (report.balanceMismatches.empty() && report.orphanTransactionIds.empty() &&
      report.duplicateTransactionIds.empty()) {
    std::cout << "Result               : OK (All balances match ledger)\n";
    return;
  }

  std::cout << "Result               : ISSUES FOUND\n";

  if (!report.balanceMismatches.empty()) {
    std::cout << "\nBalance Mismatches:\n";
    for (const AuditMismatch &mismatch : report.balanceMismatches) {
      std::cout << "  - " << mismatch.accountNumber << " | Stored: ₹"
                << formatAmount(mismatch.storedBalanceInPaise)
                << " | Expected from ledger: ₹"
                << formatAmount(mismatch.expectedBalanceInPaise) << " | Diff: ₹"
                << formatAmount(mismatch.storedBalanceInPaise -
                                mismatch.expectedBalanceInPaise)
                << '\n';
    }
    std::cout << "  (Note: Differences may indicate an opening balance without "
                 "a deposit record or manual file edits.)\n";
  }

  if (!report.orphanTransactionIds.empty()) {
    std::cout << "\nOrphan Transactions (missing account):\n";
    for (const std::string &txId : report.orphanTransactionIds) {
      std::cout << "  - " << txId << '\n';
    }
  }

  if (!report.duplicateTransactionIds.empty()) {
    std::cout << "\nDuplicate Transaction IDs:\n";
    for (const std::string &txId : report.duplicateTransactionIds) {
      std::cout << "  - " << txId << '\n';
    }
  }
}

constexpr std::int64_t kDailyTransferLimitInPaise = 2500000; // ₹25,000.00/day

const char *accountStatusToString(BankAccount::AccountStatus status) {
  switch (status) {
  case BankAccount::AccountStatus::Active:
    return "Active";
  case BankAccount::AccountStatus::Closed:
    return "Closed";
  case BankAccount::AccountStatus::Frozen:
    return "Frozen";
  }
  return "Unknown";
}

const char *txStatusToString(Transaction::TransactionStatus status) {
  switch (status) {
  case Transaction::TransactionStatus::Committed:
    return "Committed";
  case Transaction::TransactionStatus::Failed:
    return "Failed";
  case Transaction::TransactionStatus::Reversed:
    return "Reversed";
  }
  return "Unknown";
}

class TerminalEchoGuard {
private:
  bool active = false;
  termios original{};

public:
  TerminalEchoGuard() {
    if (::isatty(STDIN_FILENO) == 1 &&
        ::tcgetattr(STDIN_FILENO, &original) == 0) {
      termios noEcho = original;
      noEcho.c_lflag &= ~static_cast<tcflag_t>(ECHO);
      if (::tcsetattr(STDIN_FILENO, TCSANOW, &noEcho) == 0) {
        active = true;
      }
    }
  }

  ~TerminalEchoGuard() {
    if (active) {
      ::tcsetattr(STDIN_FILENO, TCSANOW, &original);
    }
  }

  TerminalEchoGuard(const TerminalEchoGuard &) = delete;
  TerminalEchoGuard &operator=(const TerminalEchoGuard &) = delete;
};

std::string readMaskedLine(const char *prompt, bool &ok) {
  const bool isTty = (::isatty(STDIN_FILENO) == 1);
  std::string input;
  {
    TerminalEchoGuard guard;
    std::cout << prompt << std::flush;
    ok = static_cast<bool>(std::getline(std::cin, input));
  }
  if (isTty) {
    std::cout << '\n';
  }
  return input;
}

void requireVerifiedPin(Bank &bank, const std::string &accountNumber) {
  const BankAccount &account = bank.findAccount(accountNumber);
  if (account.getStatus() == BankAccount::AccountStatus::Closed) {
    throw std::runtime_error("Account is closed.");
  }
  if (account.isFrozen()) {
    throw std::runtime_error(
        "Account is frozen. Unfreeze it before proceeding.");
  }
  if (!account.hasPin()) {
    throw std::runtime_error(
        "PIN is not set for this account. Please set a PIN first (option 10).");
  }

  bool ok = false;
  const std::string pin = readMaskedLine("Enter PIN: ", ok);
  if (!ok) {
    throw std::invalid_argument("PIN input aborted.");
  }

  if (!bank.verifyAccountPin(accountNumber, pin)) {
    FileStorage::saveAccounts(bank);
    const BankAccount &updated = bank.findAccount(accountNumber);
    if (updated.isFrozen()) {
      throw std::runtime_error(
          "Incorrect PIN. Account frozen after 3 failed attempts.");
    }
    const int remaining =
        Security::kMaxFailedPinAttempts - updated.getFailedPinAttempts();
    throw std::runtime_error("Incorrect PIN. Remaining attempts: " +
                             std::to_string(remaining));
  }

  // Reset persisted failed attempt counter if needed
  FileStorage::saveAccounts(bank);
}

void displayTransactionHistory(const std::vector<Transaction> &transactions,
                               const std::string &accountNumber) {
  bool found = false;
  for (const Transaction &transaction : transactions) {
    if (transaction.getFromAccount() == accountNumber ||
        transaction.getToAccount() == accountNumber) {
      found = true;
      std::cout << "\n-------------------------\n";
      std::cout << "Transaction ID : " << transaction.getTransactionId()
                << '\n';
      std::cout << "Amount         : ₹"
                << formatAmount(transaction.getAmountInPaise()) << '\n';
      std::cout << "Date           : " << transaction.getTimestamp() << '\n';
      std::cout << "Status         : "
                << txStatusToString(transaction.getStatus()) << '\n';
      switch (transaction.getType()) {
      case Transaction::TransactionType::Deposit:
        std::cout << "Type           : Deposit\n";
        break;

      case Transaction::TransactionType::Withdrawal:
        std::cout << "Type           : Withdrawal\n";
        break;

      case Transaction::TransactionType::Transfer:
        if (transaction.getFromAccount() == accountNumber) {
          std::cout << "Type           : Transfer (Sent to "
                    << transaction.getToAccount() << ")\n";
        } else {
          std::cout << "Type           : Transfer (Received from "
                    << transaction.getFromAccount() << ")\n";
        }
        break;

      case Transaction::TransactionType::Reversal:
        std::cout << "Type           : Reversal (Ref: "
                  << transaction.getRefTransactionId() << ", "
                  << transaction.getFromAccount() << " -> "
                  << transaction.getToAccount() << ")\n";
        break;
      }
      if (!transaction.getNote().empty()) {
        std::cout << "Note           : " << transaction.getNote() << '\n';
      }
    }
  }
  if (!found) {
    std::cout << "No Transaction Found\n";
  }
}
void display(const Bank &bank) {
  const auto &accounts = bank.getAllAccounts();

  if (accounts.empty()) {
    std::cout << "\nNo accounts found.\n";
    return;
  }

  for (const BankAccount &account : accounts) {
    std::cout << "\n-------------------------\n";
    std::cout << "Account Number : " << account.getAccountNumber() << '\n';
    std::cout << "Holder Name    : " << account.getAccountHolderName() << '\n';
    std::cout << "Phone Number   : " << account.getPhoneNumber() << '\n';
    std::cout << "Email Address  : " << account.getEmailAddress() << '\n';
    std::cout << "Address        : " << account.getAddress() << '\n';
    std::cout << "Balance        : ₹" << formatAmount(account.getBalance())
              << '\n';
    std::cout << "Status         : "
              << accountStatusToString(account.getStatus()) << '\n';
    std::cout << "PIN            : " << (account.hasPin() ? "Set" : "Not Set")
              << '\n';
  }
}

int main() {
  Bank bank;
  try {
    FileStorage::loadAccounts(bank);
    FileStorage::loadTransactions(bank);

    const std::vector<std::string> uncommittedWal =
        FileStorage::findUncommittedWalEntries();
    if (!uncommittedWal.empty()) {
      std::cerr << "Warning: Detected " << uncommittedWal.size()
                << " uncommitted WAL operation(s) from a previous crash.\n";
      for (const std::string &entry : uncommittedWal) {
        std::cerr << "  WAL: " << entry << '\n';
      }
      std::cerr
          << "Run option 9 (Audit / Reconcile Ledger) to verify balances.\n";
      FileStorage::clearWal();
    }

    for (const Transaction &transaction : bank.getAllTransactions()) {
      const std::string &from = transaction.getFromAccount();
      const std::string &to = transaction.getToAccount();
      try {
        if (!from.empty()) {
          bank.findAccount(from);
        }
        if (!to.empty()) {
          bank.findAccount(to);
        }
      } catch (const std::out_of_range &) {
        std::cerr << "Warning: Transaction " << transaction.getTransactionId()
                  << " references a missing account.\n";
      }
    }

    int choice = -1;

    do {
      std::cout << "\n========== SMART BANK ==========\n";
      std::cout << "1. Create Account\n";
      std::cout << "2. Display All Accounts\n";
      std::cout << "3. Deposit\n";
      std::cout << "4. Withdraw\n";
      std::cout << "5. Transfer Funds\n";
      std::cout << "6. Update Account Details\n";
      std::cout << "7. Close Account\n";
      std::cout << "8. View Transaction History\n";
      std::cout << "9. Audit / Reconcile Ledger\n";
      std::cout << "10. Set / Change Account PIN\n";
      std::cout << "11. Freeze Account\n";
      std::cout << "12. Unfreeze Account\n";
      std::cout << "13. Reverse a Transfer\n";
      std::cout << "0. Exit\n";
      std::cout << "Enter choice: ";

      std::string choiceLine;
      if (!std::getline(std::cin, choiceLine)) {
        std::cout << "\nInput ended. Exiting.\n";
        break;
      }

      if (!parseMenuChoice(choiceLine, choice)) {
        std::cout << "Invalid input.\n";
        continue;
      }

      try {
        if (choice == 1) {
          std::string name, phone, email, address;
          std::int64_t initialBalance;

          std::cout << "Enter name: ";
          std::getline(std::cin, name);

          std::cout << "Enter phone: ";
          std::getline(std::cin, phone);

          std::cout << "Enter email: ";
          std::getline(std::cin, email);

          std::cout << "Enter address: ";
          std::getline(std::cin, address);

          initialBalance = readAmountInPaise("Enter initial balance (rupees): ",
                                             "Invalid balance input.");

          bool pinOk = false;
          const std::string pin =
              readMaskedLine("Enter PIN (4-6 digits): ", pinOk);
          if (!pinOk) {
            throw std::invalid_argument("PIN input aborted.");
          }
          if (!Security::isValidPinFormat(pin)) {
            throw std::invalid_argument("PIN must be 4 to 6 digits");
          }

          std::string accountNumber =
              bank.createAccount(name, phone, email, address, initialBalance);
          bank.setAccountPin(accountNumber, pin);

          FileStorage::saveAccounts(bank);

          std::cout << "Account created successfully!\n";
          std::cout << "Account Number: " << accountNumber << '\n';
        }

        else if (choice == 2) {
          display(bank);
        }

        else if (choice == 3) {
          std::string accountNumber;
          std::int64_t amount;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

          amount = readAmountInPaise("Enter deposit amount (rupees): ",
                                     "Invalid amount input.");

          if (bank.hasRecentDuplicate("", accountNumber, amount,
                                      Transaction::TransactionType::Deposit)) {
            std::cout << "Warning: Identical deposit was recorded within the "
                         "last 10 seconds.\n";
            if (!confirmAction("Proceed anyway? (y/N): ")) {
              std::cout << "Deposit cancelled.\n";
              continue;
            }
          }

          try {
            const std::string txId = bank.peekNextTransactionId();
            bank.depositIntoAccount(accountNumber, amount);
            FileStorage::saveAllWithWal(bank, txId, "DEPOSIT");
            std::cout << "Deposit successful.\n";
          } catch (const std::exception &error) {
            bank.recordFailedTransaction("", accountNumber, amount,
                                         Transaction::TransactionType::Deposit,
                                         error.what());
            FileStorage::saveTransactions(bank);
            throw;
          }
        }

        else if (choice == 4) {
          std::string accountNumber;
          std::int64_t amount;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

          requireVerifiedPin(bank, accountNumber);

          amount = readAmountInPaise("Enter withdrawal amount (rupees): ",
                                     "Invalid amount input.");

          if (bank.hasRecentDuplicate(
                  accountNumber, "", amount,
                  Transaction::TransactionType::Withdrawal)) {
            std::cout << "Warning: Identical withdrawal was recorded within "
                         "the last 10 seconds.\n";
            if (!confirmAction("Proceed anyway? (y/N): ")) {
              std::cout << "Withdrawal cancelled.\n";
              continue;
            }
          }

          try {
            const std::string txId = bank.peekNextTransactionId();
            bank.withdrawFromAccount(accountNumber, amount);
            FileStorage::saveAllWithWal(bank, txId, "WITHDRAWAL");
            std::cout << "Withdrawal successful.\n";
          } catch (const std::exception &error) {
            bank.recordFailedTransaction(
                accountNumber, "", amount,
                Transaction::TransactionType::Withdrawal, error.what());
            FileStorage::saveTransactions(bank);
            throw;
          }
        }

        else if (choice == 5) {
          std::string fromAccount, toAccount;
          std::int64_t amount;

          std::cout << "Enter sender account number: ";
          std::getline(std::cin, fromAccount);

          requireVerifiedPin(bank, fromAccount);

          std::cout << "Enter receiver account number: ";
          std::getline(std::cin, toAccount);

          amount = readAmountInPaise("Enter transfer amount (rupees): ",
                                     "Invalid amount input.");

          try {
            const BankAccount &sender = bank.findAccount(fromAccount);
            if (!sender.isActive()) {
              throw std::runtime_error(sender.isFrozen()
                                           ? "Sender account is frozen"
                                           : "Sender account is closed");
            }

            const BankAccount &recipient = bank.findAccount(toAccount);
            if (recipient.getStatus() == BankAccount::AccountStatus::Closed) {
              throw std::runtime_error("Recipient account is closed");
            }

            const std::int64_t todayTotal =
                bank.getTodayTransferTotal(fromAccount);
            if (amount > kDailyTransferLimitInPaise ||
                todayTotal > kDailyTransferLimitInPaise - amount) {
              throw std::runtime_error(
                  "Daily transfer limit of ₹" +
                  formatAmount(kDailyTransferLimitInPaise) + " exceeded.");
            }

            std::cout << "Recipient      : " << recipient.getAccountHolderName()
                      << " (" << toAccount << ")\n";
            std::cout << "Transfer Amount: ₹" << formatAmount(amount) << '\n';
            if (!confirmAction("Confirm transfer? (y/N): ")) {
              std::cout << "Transfer cancelled.\n";
              continue;
            }

            if (bank.hasRecentDuplicate(
                    fromAccount, toAccount, amount,
                    Transaction::TransactionType::Transfer)) {
              std::cout
                  << "Warning: Identical transfer was recorded within the "
                     "last 10 seconds.\n";
              if (!confirmAction("Proceed anyway? (y/N): ")) {
                std::cout << "Transfer cancelled.\n";
                continue;
              }
            }

            const std::string txId = bank.peekNextTransactionId();
            bank.transferFunds(fromAccount, toAccount, amount);
            FileStorage::saveAllWithWal(bank, txId, "TRANSFER");
            std::cout << "Transfer successful.\n";
          } catch (const std::exception &error) {
            bank.recordFailedTransaction(fromAccount, toAccount, amount,
                                         Transaction::TransactionType::Transfer,
                                         error.what());
            FileStorage::saveTransactions(bank);
            throw;
          }
        }

        else if (choice == 6) {
          std::string accountNumber;
          std::string name, phone, email, address;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

          requireVerifiedPin(bank, accountNumber);

          std::cout << "Enter new name: ";
          std::getline(std::cin, name);

          std::cout << "Enter new phone: ";
          std::getline(std::cin, phone);

          std::cout << "Enter new email: ";
          std::getline(std::cin, email);

          std::cout << "Enter new address: ";
          std::getline(std::cin, address);

          bank.updateAccountDetails(accountNumber, name, phone, email, address);

          FileStorage::saveAccounts(bank);

          std::cout << "Account details updated successfully.\n";
        }

        else if (choice == 7) {
          std::string accountNumber;
          std::string accountHolderName;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

          requireVerifiedPin(bank, accountNumber);

          std::cout << "Enter account holder name: ";
          std::getline(std::cin, accountHolderName);

          bank.closeAccount(accountNumber, accountHolderName);
          FileStorage::saveAccounts(bank);

          std::cout << "Account closed successfully.\n";
        } else if (choice == 8) {
          std::string accountNumber;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);
          bank.findAccount(accountNumber);
          const auto &transaction = bank.getAllTransactions();
          displayTransactionHistory(transaction, accountNumber);

        } else if (choice == 9) {
          displayAuditReport(bank.auditLedger());

        } else if (choice == 10) {
          std::string accountNumber;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

          const BankAccount &pinAccount = bank.findAccount(accountNumber);
          if (pinAccount.getStatus() == BankAccount::AccountStatus::Closed) {
            throw std::runtime_error("Cannot set PIN on a closed account");
          }
          if (pinAccount.hasPin()) {
            requireVerifiedPin(bank, accountNumber);
          }

          bool pinOk = false;
          const std::string newPin =
              readMaskedLine("Enter new PIN (4-6 digits): ", pinOk);
          if (!pinOk) {
            throw std::invalid_argument("PIN input aborted.");
          }

          bank.setAccountPin(accountNumber, newPin);
          FileStorage::saveAccounts(bank);
          std::cout << "PIN updated successfully.\n";

        } else if (choice == 11) {
          std::string accountNumber;
          std::string accountHolderName;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

          std::cout << "Enter account holder name: ";
          std::getline(std::cin, accountHolderName);

          bank.freezeAccount(accountNumber, accountHolderName);
          FileStorage::saveAccounts(bank);
          std::cout << "Account frozen successfully.\n";

        } else if (choice == 12) {
          std::string accountNumber;
          std::string accountHolderName;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

          std::cout << "Enter account holder name: ";
          std::getline(std::cin, accountHolderName);

          bank.unfreezeAccount(accountNumber, accountHolderName);
          FileStorage::saveAccounts(bank);
          std::cout << "Account unfrozen successfully.\n";

        } else if (choice == 13) {
          std::string txId;

          std::cout << "Enter transfer transaction ID to reverse: ";
          std::getline(std::cin, txId);

          const Transaction &orig = bank.findTransaction(txId);
          if (orig.getType() != Transaction::TransactionType::Transfer) {
            throw std::runtime_error(
                "Only transfer transactions can be reversed");
          }
          if (orig.getStatus() == Transaction::TransactionStatus::Reversed) {
            throw std::runtime_error("Transaction is already reversed");
          }
          if (orig.getStatus() != Transaction::TransactionStatus::Committed) {
            throw std::runtime_error(
                "Only committed transfers can be reversed");
          }

          std::cout << "Original Transfer: " << orig.getFromAccount() << " -> "
                    << orig.getToAccount() << " | ₹"
                    << formatAmount(orig.getAmountInPaise()) << '\n';
          if (!confirmAction("Confirm reversal? (y/N): ")) {
            std::cout << "Reversal cancelled.\n";
            continue;
          }

          const std::string walTxId = bank.peekNextTransactionId();
          const std::string reversalId = bank.reverseTransfer(txId);
          FileStorage::saveAllWithWal(bank, walTxId, "REVERSAL");
          std::cout << "Transfer reversed! Reversal Transaction ID: "
                    << reversalId << '\n';

        } else if (choice != 0) {
          std::cout << "Invalid choice.\n";
        }
      } catch (const std::exception &error) {
        std::cout << "Operation failed: " << error.what() << '\n';
      }

    } while (choice != 0);

  } catch (const std::exception &error) {
    std::cerr << "Application error: " << error.what() << '\n';
    return 1;
  }

  std::cout << "Thank you for using SmartBank!\n";
  return 0;
}
