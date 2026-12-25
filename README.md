# SmartBank

A modular C++20 command-line banking system designed with strong input validation, integer-based currency arithmetic, and atomic file persistence.

> **Project Status:** Active Development — Core account management and file persistence are implemented and working. Transaction logging integration, budgeting, expense tracking, and automated tests are planned and in progress.

---

## Project Overview

SmartBank is a console-based banking application built to practice clean C++ software engineering fundamentals: object-oriented design, strict domain validation, exception-safe state updates, and reliable flat-file storage.

All monetary values are stored in **paise** (`std::int64_t`) rather than floating-point numbers to eliminate rounding errors and guard against integer overflow during deposits and transfers.

---

## Features

### Implemented
- **Account Creation** — Automatically generates unique 12-character account numbers in `MMYYYY######` format (month, year, and monthly sequence `000001`–`999999`).
- **Display All Accounts** — Lists stored account details and balances in paise.
- **Deposit & Withdraw** — Validates positive amounts, prevents `std::int64_t` overflow on deposit, and rejects insufficient-balance withdrawals.
- **Fund Transfers** — Transfers funds atomically in memory between distinct accounts with balance and recipient overflow checks.
- **Update Account Details** — Validates all fields (name, phone number, email, address) *before* mutating account state.
- **Close Account** — Enforces exact account holder name match and requires a zero balance before removal.
- **Atomic File Persistence** — Saves records to `storage/accounts.txt` using a temporary file write + `std::filesystem::rename`. Loads into a temporary vector first and validates every record (including duplicate account ID detection) before replacing in-memory accounts.
- **Interactive CLI** — Menu-driven interface (options `0`–`7`) that persists changes after every mutating operation and handles invalid numeric input cleanly.

### Implemented Model (Not Yet Integrated)
- **`Transaction`** (`include/Transaction.h`, `src/Transaction.cpp`) — Validated transaction record class supporting `Deposit`, `Withdrawal`, and `Transfer` types. Not yet wired into `Bank`, `FileStorage`, or the CLI menu.

### Planned / Stubbed (Not Yet Implemented)
- **Budgeting Module** (`include/Budget.h`, `src/Budget.cpp`)
- **Expense Tracking Module** (`include/Expense.h`)
- **Automated Unit Tests** (`tests/`)
- **Design Documentation** (`docs/`)

---

## Tech Stack

- **Language:** C++20
- **Build System:** CMake (3.20+) or direct `clang++` / `g++`
- **Standard Library Features:** `<cstdint>`, `<filesystem>`, `<fstream>`, `<iomanip>`, `<limits>`, `<stdexcept>`, `<unordered_set>`, `<vector>`
- **Compiler Warnings:** `-Wall -Wextra -Wpedantic`
- **Storage:** Pipe-delimited quoted text file (`storage/accounts.txt`)

---

## Project Architecture

```mermaid
flowchart TD
    CLI["CLI Layer (src/main.cpp)"] --> Bank["Bank (include/Bank.h, src/Bank.cpp)"]
    CLI --> Storage["FileStorage (include/FileStorage.h, src/FileStorage.cpp)"]
    Bank --> Account["BankAccount (include/Account.h, src/Account.cpp)"]
    Storage --> Bank
    Storage --> File[("storage/accounts.txt")]
    Txn["Transaction (include/Transaction.h, src/Transaction.cpp) - not yet integrated"]
```

- **`BankAccount`** — Encapsulates a single account's state and enforces invariants (non-blank strings, 10–15 digit phone format, basic email validation, non-negative balance, overflow protection).
- **`Bank`** — Manages the collection of accounts, account number generation, lookups, and cross-account operations.
- **`FileStorage`** — Handles serialization/deserialization using pipe-delimited `std::quoted` fields with atomic temp-file replacement so a write failure does not corrupt existing data.
- **`main.cpp`** — Provides the interactive CLI loop, input sanitization, and exception handling.

---

## Folder Structure

```text
SmartBank/
├── include/
│   ├── Account.h
│   ├── Bank.h
│   ├── Budget.h          # Stub (#pragma once only)
│   ├── Expense.h         # Empty placeholder
│   ├── FileStorage.h
│   └── Transaction.h     # Not yet integrated into CLI/Bank
├── src/
│   ├── Account.cpp
│   ├── Bank.cpp
│   ├── Budget.cpp        # Empty placeholder
│   ├── FileStorage.cpp
│   ├── Transaction.cpp   # Not yet integrated into CLI/Bank
│   └── main.cpp
├── storage/
│   └── accounts.example.txt   # Synthetic sample data template
├── tests/
│   └── .gitkeep
├── docs/
│   └── .gitkeep
├── .gitignore
├── CMakeLists.txt
└── README.md
```

> Runtime data file `storage/accounts.txt` is intentionally excluded from version control via `.gitignore`.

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
  src/main.cpp src/Account.cpp src/Bank.cpp src/FileStorage.cpp src/Transaction.cpp \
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
0. Exit
Enter choice: 2

-------------------------
Account Number : 122026000001
Holder Name    : Alice Example
Phone Number   : 9000000001
Email Address  : alice@example.com
Address        : 123 Test Street, Sample City
Balance        : 500000 paise

-------------------------
Account Number : 122026000002
Holder Name    : Bob Example
Phone Number   : 9000000002
Email Address  : bob@example.com
Address        : 456 Demo Road, Sample City
Balance        : 250000 paise

========== SMART BANK ==========
1. Create Account
2. Display All Accounts
3. Deposit
4. Withdraw
5. Transfer Funds
6. Update Account Details
7. Close Account
0. Exit
Enter choice: 0
Thank you for using SmartBank!
```

### Storage File Format

Each line in `storage/accounts.txt` follows:

```text
<accountNumber>|"<holderName>"|"<phoneNumber>"|"<emailAddress>"|"<address>"|<balanceInPaise>
```

---

## Current Limitations & Security Notes

- **No Authentication:** This is an educational CLI project without user login, PINs, or password hashing. `closeAccount()` only checks that the provided holder name matches the stored name.
- **Startup File Requirement:** `storage/accounts.txt` must exist before launching the application; otherwise `FileStorage::loadAccounts()` throws `"Unable to open account file"` and exits.
- **Platform Support:** `Bank::createAccount()` uses `localtime_r`, which is POSIX-specific (macOS/Linux). Windows MSVC builds would need `localtime_s` compatibility.
- **Plaintext Storage:** Account records are stored in plaintext in `storage/accounts.txt`. Do **not** store real personal or financial data.

---

## Future Improvements

- Integrate `Transaction` history tracking across deposits, withdrawals, and transfers, with file persistence and CLI history viewing.
- Implement `Budget` and `Expense` modules.
- Gracefully initialize an empty `storage/accounts.txt` on first launch if missing.
- Add unit tests in `tests/` (e.g., Catch2 or GoogleTest) covering account validation, overflow handling, transfers, and persistence edge cases.
- Add hashed PIN/passcode authentication and role-based access controls.
- Replace POSIX `localtime_r` with cross-platform date handling (e.g., C++20 `<chrono>` or conditional `localtime_s`).
- Migrate persistence from flat files to SQLite for scalability and ACID guarantees.
- Add rupee/paise formatting (`₹5,000.00`) in CLI output.
