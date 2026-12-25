# SmartBank

A modular C++20 command-line banking system designed with strong input validation, integer-based currency arithmetic, and atomic file persistence.

> **Project Status:** Active Development — Core account management, `Active`/`Frozen`/`Closed` lifecycle, salted PBKDF2-HMAC-SHA256 PIN security, daily transfer limits, transfer reversals, WAL crash-safety, ledger auditing, atomic file persistence, and unit tests are implemented and working.

---

## Project Overview

SmartBank is a console-based banking application built to practice clean C++ software engineering fundamentals: object-oriented design, strict domain validation, exception-safe state updates, and reliable flat-file storage.

All monetary values are stored in **paise** (`std::int64_t`) rather than floating-point numbers to eliminate rounding errors and guard against integer overflow during deposits and transfers.

---

## Features

### Implemented
- **Account Creation** — Automatically generates unique 12-character account numbers in `MMYYYY######` format (month, year, and monthly sequence `000001`–`999999`).
- **Display All Accounts** — Lists stored account details, balances formatted in Indian rupees (`₹`), account status (`Active` / `Frozen` / `Closed`), and whether a PIN is set.
- **Salted PBKDF2-HMAC-SHA256 PIN Security** — Mandatory 4–6 digit PIN on account creation (`Security.h` / `Security.cpp`) using a random 16-byte salt, 20,000 PBKDF2-HMAC-SHA256 iterations, constant-time comparison, and automatic account freeze after 3 consecutive failed attempts. Withdrawals, transfers, updates, and account closing all require a configured and verified PIN (legacy accounts without a PIN must set one via option `10` first).
- **Freeze / Unfreeze Account** — Supports temporary `Frozen` state (blocks withdrawals, outgoing transfers, updates, and closing while allowing deposits and history/audit viewing).
- **Deposit & Withdraw** — Validates positive amounts, prevents `std::int64_t` overflow on deposit, rejects insufficient-balance withdrawals, enforces PIN verification, and records failed attempts (`Failed` status) with failure reasons.
- **Fund Transfers & Daily Limit** — Transfers funds atomically in memory between distinct accounts with PIN verification, recipient-name confirmation, a ₹25,000.00/day transfer limit in the CLI, and recipient overflow checks.
- **Update Account Details** — Validates all fields (name, phone number, email, address) *before* mutating account state and rejects updates on closed or frozen accounts.
- **Soft-Delete Close Account** — Enforces PIN check, exact account holder name match, and zero balance, then marks the account `Closed` instead of deleting it so account numbers are never reused and transaction history stays intact.
- **Transaction Logging, Reversals & History** — Records every deposit, withdrawal, transfer, reversal, and failed attempt in `Bank` using O(1) `TXN<number>` IDs (synced on load via `std::from_chars`), persists them to `storage/transactions.txt`, and supports immutable transfer reversals (option `13`).
- **Duplicate Transaction Guard (10s window)** — Detects identical deposits, withdrawals, or transfers made within the last 10 seconds and prompts for confirmation (`y/N`) before proceeding.
- **Ledger Reconciliation / Audit Tool** — Option `9` verifies every account's stored balance against its full transaction history and flags mismatches, orphan transactions, or duplicate transaction IDs.
- **Write-Ahead Log (WAL) & Atomic File Persistence** — Saves `storage/accounts.txt` and `storage/transactions.txt` using temp-file + `std::filesystem::rename` guarded by a `fsync`-backed `storage/wal.log` (`PENDING`/`COMMITTED`) to detect uncommitted crashes on startup. Backward-compatible with legacy 6-field and 7-field account files.
- **Interactive CLI** — Menu-driven interface (options `0`–`13`) with exact string-to-paise rupee parsing, safe input handling, and clean EOF exit.
- **Masked PIN Input (`termios`)** — Suppresses terminal echo when entering PINs interactively while staying compatible with piped input.
- **Automated Unit Tests (`tests/test_smartbank.cpp`)** — Standalone C++20 unit test suite covering `Security`, `BankAccount`, `Transaction`, `Bank`, and `FileStorage` (including WAL recovery and legacy compatibility).

---

## Tech Stack

- **Language:** C++20
- **Build System:** CMake (3.20+) or direct `clang++` / `g++`
- **Standard Library & POSIX Headers:** `<array>`, `<charconv>`, `<cstdint>`, `<filesystem>`, `<fstream>`, `<iomanip>`, `<limits>`, `<random>`, `<stdexcept>`, `<string_view>`, `<unordered_map>`, `<unordered_set>`, `<vector>`, `<termios.h>`, `<unistd.h>`, `<fcntl.h>`
- **Compiler Warnings:** `-Wall -Wextra -Wpedantic`
- **Storage:** Pipe-delimited quoted text files (`storage/accounts.txt`, `storage/transactions.txt`) with `storage/wal.log` write-ahead journaling

---

## Project Architecture

```mermaid
flowchart TD
    CLI["CLI Layer (src/main.cpp)"] --> Bank["Bank (include/Bank.h, src/Bank.cpp)"]
    CLI --> Storage["FileStorage (include/FileStorage.h, src/FileStorage.cpp)"]
    CLI --> Security["Security (include/Security.h, src/Security.cpp)"]
    Bank --> Account["BankAccount (include/Account.h, src/Account.cpp)"]
    Bank --> Txn["Transaction (include/Transaction.h, src/Transaction.cpp)"]
    Account --> Security
    Storage --> Bank
    Storage --> AccFile[("storage/accounts.txt")]
    Storage --> TxnFile[("storage/transactions.txt")]
    Storage --> WalFile[("storage/wal.log")]
```

- **`BankAccount`** — Encapsulates a single account's state, `Active`/`Frozen`/`Closed` status, and salted PBKDF2 PIN credentials, enforcing invariants (non-blank strings, strict phone/email validation, non-negative balance, overflow protection, zero balance on close, and 3-strike PIN auto-freeze).
- **`Transaction`** — Validated record for `Deposit`, `Withdrawal`, `Transfer`, and `Reversal` operations with `Committed`/`Failed`/`Reversed` lifecycle tracking.
- **`Security`** — Implements RFC 6234 SHA-256, RFC 2104 HMAC-SHA256, and RFC 2898 PBKDF2-HMAC-SHA256 (16-byte `/dev/urandom` salt, 20,000 iterations) with constant-time verification.
- **`Bank`** — Manages accounts and transactions, generates unique account numbers and O(1) `TXN` IDs, handles lookups, transfer reversals, daily totals, duplicate detection, and ledger auditing.
- **`FileStorage`** — Handles serialization/deserialization using pipe-delimited `std::quoted` fields with atomic temp-file replacement and `fsync`-backed WAL journaling.
- **`main.cpp`** — Provides the interactive CLI loop (`0`–`13`), masked PIN prompts, exact string-to-paise rupee parsing, Indian comma formatting (`₹`), daily transfer limits, receiver confirmation, and clean EOF handling.

---

## Folder Structure

```text
SmartBank/
├── include/
│   ├── Account.h
│   ├── Bank.h
│   ├── FileStorage.h
│   ├── Security.h
│   └── Transaction.h
├── src/
│   ├── Account.cpp
│   ├── Bank.cpp
│   ├── FileStorage.cpp
│   ├── Security.cpp
│   ├── Transaction.cpp
│   └── main.cpp
├── storage/
│   └── accounts.example.txt   # Synthetic sample data template
├── tests/
│   └── test_smartbank.cpp
├── .gitignore
├── CMakeLists.txt
└── README.md
```

> Runtime data files (`storage/accounts.txt`, `storage/transactions.txt`, and `storage/wal.log`) are intentionally excluded from version control via `.gitignore`. `storage/transactions.txt` is created automatically on the first transaction if missing.

---

## Installation & Setup

### Prerequisites
- A C++20-compatible compiler (`clang++` or `g++`)
- **macOS or Linux** *(uses POSIX `localtime_r` in `src/Bank.cpp`)*
- Optional: CMake 3.20+

### 1. Clone the repository
```bash
git clone https://github.com/<your-username>/SmartBank.git
cd SmartBank
```

### 2. Initialize sample storage data
Copy the synthetic sample template into `storage/accounts.txt` before running:
```bash
cp storage/accounts.example.txt storage/accounts.txt
```

### 3. Build the project

**Option A — Using `clang++` (verified on macOS):**
```bash
clang++ -std=c++20 -Wall -Wextra -Wpedantic -Iinclude \
  src/main.cpp src/Account.cpp src/Bank.cpp src/FileStorage.cpp src/Security.cpp src/Transaction.cpp \
  -o SmartBank
```

**Option B — Using CMake (requires CMake 3.20+):**
```bash
cmake -S . -B build
cmake --build build
```

---

## How to Run

Run from the **project root directory** so the relative path `storage/accounts.txt` resolves correctly:

```bash
# If built with clang++:
./SmartBank

# If built with CMake:
./build/SmartBank

# Run unit tests (if built with CMake):
ctest --test-dir build --output-on-failure

# Or compile and run unit tests directly with clang++:
clang++ -std=c++20 -Wall -Wextra -Wpedantic -Iinclude \
  tests/test_smartbank.cpp src/Account.cpp src/Bank.cpp src/FileStorage.cpp src/Security.cpp src/Transaction.cpp \
  -o SmartBankTests && ./SmartBankTests
```

---

## Usage Example

Running the compiled binary with the sample data from `storage/accounts.example.txt` and selecting `2` (Display All Accounts), followed by `0` (Exit):

```text
========== SMART BANK ==========
1. Create Account
2. Display All Accounts
3. Deposit
4. Withdraw
5. Transfer Funds
6. Update Account Details
7. Close Account
8. View Transaction History
9. Audit / Reconcile Ledger
10. Set / Change Account PIN
11. Freeze Account
12. Unfreeze Account
13. Reverse a Transfer
0. Exit
Enter choice: 2

-------------------------
Account Number : 122026000001
Holder Name    : Alice Example
Phone Number   : 9000000001
Email Address  : alice@example.com
Address        : 123 Test Street, Sample City
Balance        : ₹5,000.00
Status         : Active
PIN            : Not Set

-------------------------
Account Number : 122026000002
Holder Name    : Bob Example
Phone Number   : 9000000002
Email Address  : bob@example.com
Address        : 456 Demo Road, Sample City
Balance        : ₹2,500.00
Status         : Active
PIN            : Not Set

========== SMART BANK ==========
1. Create Account
2. Display All Accounts
3. Deposit
4. Withdraw
5. Transfer Funds
6. Update Account Details
7. Close Account
8. View Transaction History
9. Audit / Reconcile Ledger
10. Set / Change Account PIN
11. Freeze Account
12. Unfreeze Account
13. Reverse a Transfer
0. Exit
Enter choice: 0
Thank you for using SmartBank!
```

### Storage File Format

Each line in `storage/accounts.txt` follows (`<status>`: `0` = `Active`, `1` = `Closed`, `2` = `Frozen`; backward-compatible with legacy 6-field and 7-field lines):

```text
<accountNumber>|"<holderName>"|"<phoneNumber>"|"<emailAddress>"|"<address>"|<balanceInPaise>|<status>|"<pinSalt>"|"<pinHash>"|<failedPinAttempts>
```

Each line in `storage/transactions.txt` follows (`<type>`: `0` = `Deposit`, `1` = `Withdrawal`, `2` = `Transfer`, `3` = `Reversal`; `<status>`: `0` = `Committed`, `1` = `Failed`, `2` = `Reversed`; backward-compatible with legacy 6-field lines):

```text
<transactionId>|<amountInPaise>|"<timestamp>"|"<fromAccount>"|"<toAccount>"|<type>|<status>|"<refTransactionId>"|"<note>"
```

---

## Current Limitations & Security Notes

- **PIN Enforcement Scope:** New accounts require a 4–6 digit PBKDF2-HMAC-SHA256 PIN (with 3-strike auto-freeze) and all withdrawals, transfers, updates, and account closures require PIN verification (legacy accounts loaded without a PIN must set one via option `10` before transacting), while `freezeAccount()`, `unfreezeAccount()`, and `reverseTransfer()` operate without separate admin roles.
- **Startup File Requirement:** `storage/accounts.txt` must exist before launching the application; otherwise `FileStorage::loadAccounts()` throws `"Unable to open account file"` and exits.
- **Platform Support:** `Bank::createAccount()`, `Bank::getCurrentTimestamp()`, `FileStorage` WAL (`fsync`), and `main.cpp` masked PIN input (`termios.h`) target POSIX platforms (macOS/Linux).
- **Plaintext Account Metadata:** Customer details and transaction logs are stored in plaintext in `storage/`; only PINs are salted and hashed. Do **not** store real personal or financial data.

---

## Future Improvements

- Gracefully initialize an empty `storage/accounts.txt` on first launch if missing.
- Add role-based admin authentication for freeze/unfreeze and transfer reversals.
- Add cross-platform support (Windows `localtime_s` / Console mode / SQLite WAL) so builds do not rely on POSIX APIs.
- Migrate persistence from flat files to SQLite for single-transaction ACID guarantees across accounts and transactions.
