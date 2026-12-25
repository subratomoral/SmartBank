#include "../include/Bank.h"
#include "../include/FileStorage.h"

#include <exception>
#include <iostream>
#include <limits>
#include <string>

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
    std::cout << "Balance        : " << account.getBalance() << " paise\n";
  }
}

int main() {
  Bank bank;
  try {
    FileStorage::loadAccounts(bank);

    int choice;

    do {
      std::cout << "\n========== SMART BANK ==========\n";
      std::cout << "1. Create Account\n";
      std::cout << "2. Display All Accounts\n";
      std::cout << "3. Deposit\n";
      std::cout << "4. Withdraw\n";
      std::cout << "5. Transfer Funds\n";
      std::cout << "6. Update Account Details\n";
      std::cout << "7. Close Account\n";
      std::cout << "0. Exit\n";
      std::cout << "Enter choice: ";

      if (!(std::cin >> choice)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input.\n";
        continue;
      }

      std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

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

          std::cout << "Enter initial balance (paise): ";
          if (!(std::cin >> initialBalance)) {
            throw std::invalid_argument("Invalid balance input.");
          }
          std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

          std::string accountNumber =
              bank.createAccount(name, phone, email, address, initialBalance);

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

          std::cout << "Enter deposit amount (paise): ";
          if (!(std::cin >> amount)) {
            throw std::invalid_argument("Invalid amount input.");
          }
          std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

          bank.depositIntoAccount(accountNumber, amount);
          FileStorage::saveAccounts(bank);

          std::cout << "Deposit successful.\n";
        }

        else if (choice == 4) {
          std::string accountNumber;
          std::int64_t amount;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

          std::cout << "Enter withdrawal amount (paise): ";
          if (!(std::cin >> amount)) {
            throw std::invalid_argument("Invalid amount input.");
          }
          std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

          bank.withdrawFromAccount(accountNumber, amount);
          FileStorage::saveAccounts(bank);

          std::cout << "Withdrawal successful.\n";
        }

        else if (choice == 5) {
          std::string fromAccount, toAccount;
          std::int64_t amount;

          std::cout << "Enter sender account number: ";
          std::getline(std::cin, fromAccount);

          std::cout << "Enter receiver account number: ";
          std::getline(std::cin, toAccount);

          std::cout << "Enter transfer amount (paise): ";
          if (!(std::cin >> amount)) {
            throw std::invalid_argument("Invalid amount input.");
          }
          std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

          bank.transferFunds(fromAccount, toAccount, amount);
          FileStorage::saveAccounts(bank);

          std::cout << "Transfer successful.\n";
        }

        else if (choice == 6) {
          std::string accountNumber;
          std::string name, phone, email, address;

          std::cout << "Enter account number: ";
          std::getline(std::cin, accountNumber);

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

          std::cout << "Enter account holder name: ";
          std::getline(std::cin, accountHolderName);

          bank.closeAccount(accountNumber, accountHolderName);
          FileStorage::saveAccounts(bank);

          std::cout << "Account closed successfully.\n";
        }

        else if (choice != 0) {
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
