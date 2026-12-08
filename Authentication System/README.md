# Authentication System

A console-based Authentication System written in C that unifies and upgrades the standalone exercises (`Project-1-1.c`, `Project-1-2.c`, and `Project-2-1.c`) into a single multi-user application (`AuthenticationSystem.c`) featuring salted SHA-256 password hashing, masked password entry, session management, credential recovery, and persistent flat-file storage (`accounts.txt`).

---

## Features

The main menu provides 6 operations covering registration, authentication, recovery, and account management:

1. **Sign Up**
   - Collects First Name, Last Name, unique Username (3–24 chars: alphanumeric, `_`, `.`, `-`), Phone Number (7–15 digits), Gender (`M`/`F`/`O`), and Date of Birth (`DD/MM/YYYY` or `YYYY-MM-DD`).
   - Validates password length (6–32 characters, no spaces or `|`), confirms with masked input (`*` on interactive Windows consoles), salts with a 16-hex-char salt, and stores the SHA-256 digest.
2. **Login / View Profile & Logout**
   - Authenticates against the salted SHA-256 hash with up to 3 attempts per session.
   - Displays a welcome banner and user profile card on login and tracks the active session (`Session: <username>`).
   - When already logged in, lets the user view their profile or log out.
3. **Recover Account**
   - **Recover Username**: Searches registered accounts using Phone Number and Date of Birth.
   - **Reset Forgotten Password**: Verifies Username, Phone Number, Date of Birth, and a random 6-digit verification challenge before setting a new salted SHA-256 password.
4. **Change Password**
   - Uses the active logged-in account (or prompts for Username), verifies the current password (up to 3 attempts) and a random 6-digit verification challenge, then updates and re-salts the password.
5. **Delete Account**
   - Authenticates the target account via current password, displays the account profile, confirms permanent deletion (`y/n`), updates the active session, and removes the record from `accounts.txt`.
6. **Exit**
   - Releases dynamically allocated memory and exits cleanly.

---

## File Database Format (`accounts.txt`)

Registered accounts are stored line-by-line in a pipe-delimited (`|`) text file created automatically in the working directory:

```text
Username|FirstName|LastName|Phone|Gender|DOB|Salt|SHA256Hash|CreatedAt
```

Example:

```text
alice_w|Alice|Wonder|+1-555-111-2222|F|15/05/1998|dedb10e180ce5a1a|ac8946fbf6b8713c873c2a279ec07f12d9f9a0d11e7535471b1d5402d88e2af6|2026-12-08 14:42:51
```

---

## Project Structure

```text
Authentication System/
├── AuthenticationSystem.c    # Unified C source file (SHA-256 hashing, auth flows, UI, file I/O)
├── AuthenticationSystem.exe  # Compiled executable binary (Windows)
└── README.md                 # Project documentation
```

*(Data file `accounts.txt` is generated at runtime in the working directory.)*

---

## How to Compile and Run

### Prerequisites

- A C99-compatible compiler (`gcc`, `clang`, or MSVC)

### 1. Compile

Open your terminal in this directory and run:

```bash
gcc -std=c99 -Wall -Wextra -Werror AuthenticationSystem.c -o AuthenticationSystem.exe
```

*(On Linux/macOS, omit `.exe`.)*

### 2. Run

On Windows (PowerShell / Command Prompt):

```bash
.\AuthenticationSystem.exe
```

On Linux/macOS:

```bash
./AuthenticationSystem
```

---

## Security & Implementation Highlights

- **Salted SHA-256 Passwords**: Includes a self-contained pure-C SHA-256 implementation (`sha256Hex`); plaintext passwords are never saved to disk or displayed on screen.
- **Masked Password Input**: Masks typed characters with `*`, supports Backspace editing (`\b \b`), and ignores whitespace/control scan codes on interactive Windows consoles (with automatic `fgets` fallback for piped input).
- **Atomic File Replacement**: Writes account updates to `accounts.txt.tmp` before replacing `accounts.txt`, and rejects `|` in text inputs to preserve delimiter integrity.
