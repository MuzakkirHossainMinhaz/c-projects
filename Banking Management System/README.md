# Banking Management System

A command-line Banking Management System written in C with PIN-protected account operations, exact integer-cent currency handling, tabular account statements, and persistent flat-file storage (`accounts.txt` and `transactions.txt`).

---

## Features

The main menu provides 8 operations covering the full account lifecycle:

1. **Create Account**
   - Assigns sequential unique account numbers starting at `100001` (never reused after an account is closed).
   - Collects account holder name, account type (`Savings` or `Current`), validated phone number (7–15 digits), confirmed 4-digit numeric PIN (masked with `*` on interactive Windows terminals), and initial deposit (`>= $0.00`).
2. **Deposit Amount**
   - Looks up the target account by account number, previews the holder name and account type, validates the deposit amount, and requires `y/n` confirmation before crediting.
   - Logs a `DEPOSIT` transaction and prints a receipt with transaction ID and updated balance.
3. **Withdraw Amount**
   - Authenticates with account number and 4-digit PIN (up to 3 attempts).
   - Enforces available balance checks to prevent overdrafts, logs a `WITHDRAW` transaction, and prints a withdrawal receipt.
4. **Transfer Amount**
   - Authenticates the source account via PIN, verifies a distinct active destination account, checks available funds, and prompts for `y/n` confirmation.
   - Atomically updates both balances and records paired `TRANSFER_OUT` and `TRANSFER_IN` transactions.
5. **Check Balance**
   - Authenticates with PIN and displays an account summary card (account number, holder name, type, phone number, opened timestamp, and formatted balance).
6. **Print Statement**
   - Authenticates with PIN and renders an aligned ASCII transaction table (`TxID`, `Date & Time`, `Type`, `Description`, `Debit`, `Credit`, `Balance`) along with total credits, total debits, and transaction count.
   - Optionally exports the statement to `statement_<accountNumber>.txt`.
7. **Close Account**
   - Authenticates with PIN, displays the account summary and any remaining balance to be settled/disbursed, requires `y/n` confirmation, logs a `CLOSE` entry, and removes the account from active records.
8. **Exit**
   - Releases dynamically allocated memory and exits cleanly.

---

## File Database Format

All records are stored in human-readable pipe-delimited (`|`) text files created automatically in the working directory:

### `accounts.txt`

```text
NEXT_ACCOUNT|100003
100001|Alice Johnson|Savings|+1-555-123-4567|1234|849.25|2026-12-04 22:51:02
100002|Bob Smith|Current|5559876543|5678|401.00|2026-12-04 22:51:02
```

### `transactions.txt`

```text
NEXT_TX|7
1|100001|2026-12-04 22:51:02|OPEN|1000.50|1000.50|0|Initial deposit
2|100002|2026-12-04 22:51:02|OPEN|250.25|250.25|0|Initial deposit
3|100001|2026-12-04 22:51:02|DEPOSIT|199.50|1200.00|0|Cash deposit
4|100001|2026-12-04 22:51:02|WITHDRAW|200.00|1000.00|0|Cash withdrawal
5|100001|2026-12-04 22:51:02|TRANSFER_OUT|150.75|849.25|100002|Transfer to #100002 (Bob Smith)
6|100002|2026-12-04 22:51:02|TRANSFER_IN|150.75|401.00|100001|Transfer from #100001 (Alice Johnson)
```

---

## Project Structure

```text
Banking Management System/
├── BankingManagementSystem.c    # Main C source file (banking logic, PIN auth, statements, file I/O)
├── BankingManagementSystem.exe  # Compiled executable binary (Windows)
└── README.md                    # Project documentation
```

*(Data files `accounts.txt`, `transactions.txt`, and exported `statement_<accountNumber>.txt` files are generated at runtime in the working directory.)*

---

## How to Compile and Run

### Prerequisites

- A C99-compatible compiler (`gcc`, `clang`, or MSVC)

### 1. Compile

Open your terminal in this directory and run:

```bash
gcc -std=c99 -Wall -Wextra -Werror BankingManagementSystem.c -o BankingManagementSystem.exe
```

*(On Linux/macOS, omit `.exe`.)*

### 2. Run

On Windows (PowerShell / Command Prompt):

```bash
.\BankingManagementSystem.exe
```

On Linux/macOS:

```bash
./BankingManagementSystem
```

---

## Implementation Highlights

- **Exact Currency Arithmetic**: Parses and stores monetary amounts as 64-bit integer cents (`long long`), avoiding binary floating-point rounding drift.
- **Safe File Updates**: Writes account and transaction updates to temporary `.tmp` files before replacing `accounts.txt` and `transactions.txt`.
- **Robust Input Validation**: Reads lines via `fgets` with overflow trimming, rejects reserved `|` delimiters, validates numeric inputs and currency decimals (up to 2 decimal places), and supports `0` to cancel account/amount prompts.
