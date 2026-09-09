# Library Management System

A clean, console-based Library Management System written in C. I created this project to manage book records, stock quantities, and inventory pricing directly from the terminal without relying on external heavyweight database engines. Everything is stored in a simple, human-readable text file (`data.txt`).

---

## What It Does

This system handles the day-to-day operations needed to keep a small or medium library inventory organized:

1. **Add Book**
   - Automatically generates an incremental Book ID (starts at `1001`).
   - Collects the book title, author, category/genre, available copies, and unit price.
   - Preserves multi-word titles and author names with spaces cleanly.

2. **Show Books List**
   - Renders the full catalog in a neat, aligned ASCII table.
   - Shows total unique titles, total copies in stock, and total inventory value.

3. **Update Book**
   - Look up any book by ID.
   - Modify title, author, category, stock count, or price.
   - Pressing **Enter** without typing keeps the current value, so you don't have to re-type everything just to tweak one field.

4. **Delete Book**
   - Search by ID, view the book's details, and confirm with `y/n` before removing it.
   - Keeps your records clean without accidental drops.

5. **Search Book**
   - Search by exact Book ID for instant lookup.
   - Or search by Title / Author name with case-insensitive keyword matching.

6. **Help & Guide**
   - Built-in help screen explaining all commands, file formatting, and default settings.

7. **Security & Authentication**
   - Admin login screen with masked password typing (`*`).
   - Default admin password: `@dmin`.
   - Protects against brute-force lockouts (up to 3 attempts).

---

## File Database Format (`data.txt`)

All books are stored line-by-line using a pipe (`|`) delimiter. This makes it easy to inspect or edit in any text editor if needed:

```text
ID|Title|Author|Category|Quantity|Price
```

### Preloaded Default Data

The project comes pre-configured with 5 standard programming and computer science titles starting at ID `1001`:

```text
1001|The C Programming Language|Dennis Ritchie|Computer Science|15|45.50
1002|Clean Code|Robert C. Martin|Software Engineering|10|39.99
1003|Structure and Interpretation of Computer Programs|Harold Abelson|Computer Science|8|55.00
1004|Introduction to Algorithms|Thomas H. Cormen|Algorithms|6|85.00
1005|The Pragmatic Programmer|Andrew Hunt|Software Engineering|12|42.00
```

When you add a new book, the system scans existing IDs and automatically assigns `1006`, then `1007`, and so on.

---

## Project Structure

```text
Library Management System/
├── LibraryManagement.c   # Main C source code (logic, menus, file I/O)
├── data.txt              # Flat-file database storing all book records
├── LibraryManagement.exe # Compiled executable (Windows)
└── README.md             # Project documentation and guide
```

---

## How to Compile and Run

### Prerequisites

- Windows OS
- GCC compiler (such as MinGW or MinGW-w64)

### 1. Compile

Open your terminal (PowerShell, Command Prompt, or Git Bash) in this directory and run:

```bash
gcc -Wall -Wextra LibraryManagement.c -o LibraryManagement.exe
```

### 2. Run

Launch the compiled binary:

```bash
.\LibraryManagement.exe
```

### 3. Log In

When prompted:

- **Password**: `@dmin`

Once authenticated, the main menu will appear with options `[1]` through `[7]`.

---

## Console UI Highlights

- **Standard 80-100 column layout**: Designed with border lines and clean headers so text never overflows or wraps awkwardly.
- **Robust input handling**: Uses `fgets` and custom trimming to avoid `scanf` newline buffer bugs.
- **Immediate autosave**: Every time a book is added, edited, or removed, `data.txt` is updated right away.
