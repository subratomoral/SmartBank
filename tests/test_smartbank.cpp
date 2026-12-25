#include "../include/Account.h"
#include "../include/Bank.h"
#include "../include/FileStorage.h"
#include "../include/Security.h"
#include "../include/Transaction.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int gTotalTests = 0;
int gFailedTests = 0;

void expect(bool condition, const std::string &name) {
  ++gTotalTests;
  if (!condition) {
    ++gFailedTests;
    std::cerr << "[FAIL] " << name << '\n';
  }
}

template <typename ExceptionT, typename Fn>
void expectThrows(Fn &&fn, const std::string &name) {
  ++gTotalTests;
  try {
    fn();
    ++gFailedTests;
    std::cerr << "[FAIL] " << name << " (expected exception, none thrown)\n";
  } catch (const ExceptionT &) {
    // Expected
  } catch (const std::exception &e) {
    ++gFailedTests;
    std::cerr << "[FAIL] " << name << " (unexpected exception: " << e.what()
              << ")\n";
  }
}

void testSecurity() {
  expect(Security::isValidPinFormat("1234"), "4-digit PIN valid");
  expect(Security::isValidPinFormat("123456"), "6-digit PIN valid");
  expect(!Security::isValidPinFormat("123"), "3-digit PIN rejected");
  expect(!Security::isValidPinFormat("1234567"), "7-digit PIN rejected");
  expect(!Security::isValidPinFormat("12a4"), "non-digit PIN rejected");

  const std::string salt1 = Security::generateSaltHex();
  const std::string salt2 = Security::generateSaltHex();
  expect(salt1.size() == 32 && salt2.size() == 32, "16-byte hex salt length");
  expect(salt1 != salt2, "salts are unique");

  const std::string hash1 = Security::hashPin("1234", salt1, 100);
  const std::string hash2 = Security::hashPin("1234", salt2, 100);
  expect(hash1.size() == 64 && hash1 != hash2,
         "same PIN with different salts produces different hashes");
  expect(Security::verifyPin("1234", salt1, hash1, 100),
         "PIN verification succeeds");
  expect(!Security::verifyPin("9999", salt1, hash1, 100),
         "wrong PIN verification fails");
  expect(Security::constantTimeEquals("abc", "abc"), "constantTimeEquals match");
  expect(!Security::constantTimeEquals("abc", "abd"),
         "constantTimeEquals mismatch");
  expect(!Security::constantTimeEquals("abc", "ab"),
         "constantTimeEquals length mismatch");
}

void testAccountValidationAndStatus() {
  expectThrows<std::invalid_argument>(
      [] {
        BankAccount("Alice", "122026000001", -1, "9000000001",
                    "alice@example.com", "123 St");
      },
      "negative initial balance rejected");

  expectThrows<std::invalid_argument>(
      [] {
        BankAccount("Alice", "122026000001", 0, "9000000001", "a@@b.com",
                    "123 St");
      },
      "double-@ email rejected");

  expectThrows<std::invalid_argument>(
      [] {
        BankAccount("Alice", "122026000001", 0, "9000000001", "a@b/c.com",
                    "123 St");
      },
      "invalid domain char in email rejected");

  expectThrows<std::invalid_argument>(
      [] {
        BankAccount("Alice", "122026000001", 0, "++++1234567890()",
                    "alice@example.com", "123 St");
      },
      "malformed phone rejected");

  BankAccount acc("Alice", "122026000001", 10000, "+91-90000-00001",
                  "alice@example.com", "123 St");
  acc.deposit(5000);
  expect(acc.getBalance() == 15000, "deposit updates balance");

  expectThrows<std::overflow_error>(
      [&] { acc.deposit(std::numeric_limits<std::int64_t>::max()); },
      "deposit overflow throws");

  acc.withdraw(5000);
  expect(acc.getBalance() == 10000, "withdraw updates balance");
  expectThrows<std::runtime_error>([&] { acc.withdraw(20000); },
                                   "insufficient balance throws");

  // PIN & 3-strike freeze
  expect(!acc.hasPin() && !acc.verifyPin("1234"),
         "verifyPin returns false when no PIN is set");
  acc.setPin("4321");
  expect(acc.hasPin(), "hasPin true after setPin");
  expect(!acc.verifyPin("0000") && acc.getFailedPinAttempts() == 1 &&
             acc.isActive(),
         "1st wrong PIN increments counter");
  expect(!acc.verifyPin("0000") && acc.getFailedPinAttempts() == 2 &&
             acc.isActive(),
         "2nd wrong PIN increments counter");
  expect(!acc.verifyPin("0000") && acc.getFailedPinAttempts() == 3 &&
             acc.isFrozen(),
         "3rd wrong PIN freezes account");

  // Frozen guards
  expectThrows<std::runtime_error>([&] { acc.withdraw(100); },
                                   "frozen blocks withdraw");
  acc.deposit(100);
  expect(acc.getBalance() == 10100, "frozen still allows deposit");

  acc.unfreeze();
  expect(acc.isActive() && acc.getFailedPinAttempts() == 0,
         "unfreeze restores Active and resets failed attempts");
  expect(acc.verifyPin("4321"), "correct PIN succeeds after unfreeze");

  // Close guards
  expectThrows<std::runtime_error>([&] { acc.close(); },
                                   "close non-zero balance throws");
  acc.withdraw(10100);
  acc.close();
  expect(acc.getStatus() == BankAccount::AccountStatus::Closed,
         "close succeeds at zero balance");
  expectThrows<std::runtime_error>([&] { acc.deposit(100); },
                                   "closed blocks deposit");
}

void testBankOperationsReversalAndAudit() {
  Bank bank;
  const std::string a1 = bank.createAccount(
      "Alice", "9000000001", "alice@example.com", "123 St", 0);
  const std::string a2 = bank.createAccount(
      "Bob", "9000000002", "bob@example.com", "456 Rd", 0);
  expect(a1 != a2, "distinct account numbers generated");

  bank.depositIntoAccount(a1, 50000);
  bank.depositIntoAccount(a2, 10000);
  bank.transferFunds(a1, a2, 15000);

  expect(bank.findAccount(a1).getBalance() == 35000,
         "sender balance after transfer");
  expect(bank.findAccount(a2).getBalance() == 25000,
         "recipient balance after transfer");
  expect(bank.getTodayTransferTotal(a1) == 15000,
         "daily transfer total tracks transfer");

  const std::string revId = bank.reverseTransfer("TXN3");
  expect(revId == "TXN4", "reversal gets next TXN ID");
  expect(bank.findAccount(a1).getBalance() == 50000,
         "sender refunded after reversal");
  expect(bank.findAccount(a2).getBalance() == 10000,
         "recipient debited after reversal");
  expect(bank.findTransaction("TXN3").getStatus() ==
             Transaction::TransactionStatus::Reversed,
         "original transfer marked Reversed");
  expectThrows<std::runtime_error>([&] { bank.reverseTransfer("TXN3"); },
                                   "double reversal blocked");

  bank.recordFailedTransaction(a1, a2, 999999,
                               Transaction::TransactionType::Transfer,
                               "Limit exceeded");
  const AuditReport report = bank.auditLedger();
  expect(report.balanceMismatches.empty() &&
             report.orphanTransactionIds.empty() &&
             report.duplicateTransactionIds.empty(),
         "audit passes with reversal and failed transaction");

  // Closed account number is never reused
  const std::string a3 = bank.createAccount(
      "Charlie", "9000000003", "c@example.com", "789 Ln", 0);
  bank.closeAccount(a3, "Charlie");
  const std::string a4 = bank.createAccount(
      "Dana", "9000000004", "d@example.com", "101 Ave", 0);
  expect(a4 != a3, "closed account number not reused");
}

void testFileStorageAndWal() {
  const std::filesystem::path testDir =
      std::filesystem::temp_directory_path() / "smartbank_unit_tests";
  std::error_code ec;
  std::filesystem::remove_all(testDir, ec);
  std::filesystem::create_directories(testDir);

  const std::string accPath = (testDir / "accounts.txt").string();
  const std::string txPath = (testDir / "transactions.txt").string();
  const std::string walPath = (testDir / "wal.log").string();

  Bank bank;
  const std::string a1 = bank.createAccount(
      "Eve \"E\" \\ O'Brien", "+91-98765-43210", "eve@example.com",
      "10, Park Ave", 0);
  const std::string a2 = bank.createAccount(
      "Frank", "9000000002", "frank@example.com", "20, Main St", 0);
  bank.setAccountPin(a1, "1357");
  bank.depositIntoAccount(a1, 20000);
  bank.transferFunds(a1, a2, 5000);
  bank.reverseTransfer("TXN2");
  bank.recordFailedTransaction(a1, "", 999999,
                               Transaction::TransactionType::Withdrawal,
                               "Insufficient balance");

  FileStorage::saveAllWithWal(bank, "TXN4", "TEST_SAVE", accPath, txPath,
                              walPath);
  expect(!std::filesystem::exists(walPath), "WAL cleared after clean commit");

  Bank reloaded;
  FileStorage::loadAccounts(reloaded, accPath);
  FileStorage::loadTransactions(reloaded, txPath);

  expect(reloaded.getAccountCount() == 2, "reloaded account count matches");
  expect(reloaded.findAccount(a1).hasPin() &&
             reloaded.verifyAccountPin(a1, "1357"),
         "reloaded PIN verifies");
  expect(reloaded.getAllTransactions().size() == 4,
         "reloaded transaction count matches");
  const AuditReport report = reloaded.auditLedger();
  expect(report.balanceMismatches.empty() &&
             report.orphanTransactionIds.empty() &&
             report.duplicateTransactionIds.empty(),
         "reloaded ledger audit passes");

  // Uncommitted WAL detection
  {
    std::ofstream walOut(walPath);
    walOut << "PENDING|TXN99|TRANSFER\nPENDING|TXN98|DEPOSIT\nCOMMITTED|TXN98\n";
  }
  const auto uncommitted = FileStorage::findUncommittedWalEntries(walPath);
  expect(uncommitted.size() == 1 && uncommitted[0] == "PENDING|TXN99|TRANSFER",
         "detects only uncommitted WAL entry");
  FileStorage::clearWal(walPath);
  expect(!std::filesystem::exists(walPath), "clearWal removes WAL file");

  // Legacy 6-field accounts.txt compatibility
  const std::string legacyPath = (testDir / "legacy_accounts.txt").string();
  {
    std::ofstream legacyOut(legacyPath);
    legacyOut << "122026000001|\"Legacy\"|\"9000000001\"|\"leg@example.com\"|"
                 "\"Addr\"|1000\n";
  }
  Bank legacyBank;
  FileStorage::loadAccounts(legacyBank, legacyPath);
  expect(legacyBank.getAccountCount() == 1 &&
             legacyBank.findAccount("122026000001").isActive() &&
             !legacyBank.findAccount("122026000001").hasPin(),
         "legacy 6-field account loads as Active without PIN");

  std::filesystem::remove_all(testDir, ec);
}

} // namespace

int main() {
  testSecurity();
  testAccountValidationAndStatus();
  testBankOperationsReversalAndAudit();
  testFileStorageAndWal();

  std::cout << "SmartBank Unit Tests: " << (gTotalTests - gFailedTests) << "/"
            << gTotalTests << " passed.\n";
  return gFailedTests == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
