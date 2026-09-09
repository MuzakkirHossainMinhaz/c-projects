#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>
#include <conio.h>
#include <io.h>

#define DATA_FILE "data.txt"
#define MAX_BOOKS 1000
#define INITIAL_ID 1001
#define ADMIN_PASS "@dmin"

typedef struct {
    int id;
    char title[100];
    char author[80];
    char category[50];
    int quantity;
    float price;
} Book;

Book books[MAX_BOOKS];
int bookCount = 0;

/* Function prototypes */
void clearScreen();
void pauseScreen();
void printHeader(const char *title);
void printDivider();
void trimString(char *str);
int containsIgnoreCase(const char *haystack, const char *needle);
void getPasswordInput(char *password, int maxLen);
int authenticate();

void loadBooks();
void saveBooks();
int getNextBookId();
int findBookIndexById(int id);
void displayBookTableRow(const Book *b);
void printTableHeader();
void printTableFooter();

void menu();
void addBook();
void showBooksList();
void updateBook();
void deleteBook();
void searchBook();
void searchById();
void searchByName();
void showHelp();

int main() {
    /* Set Windows console title */
    SetConsoleTitleA("Library Management System");

    /* Load initial database */
    loadBooks();

    /* Authenticate admin */
    if (!authenticate()) {
        printf("\n\n[ACCESS DENIED] Too many failed attempts. Exiting program...\n");
        Sleep(2000);
        return 1;
    }

    /* Start main application loop */
    menu();

    return 0;
}

void clearScreen() {
    system("cls");
}

void pauseScreen() {
    printf("\nPress [Enter] to continue...");
    fflush(stdout);
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

void printHeader(const char *title) {
    clearScreen();
    printf("=================================================================================================\n");
    printf("                                   LIBRARY MANAGEMENT SYSTEM                                     \n");
    if (title && strlen(title) > 0) {
        int len = (int)strlen(title);
        int pad = (97 - len) / 2;
        if (pad < 0) pad = 0;
        printf("%*s%s\n", pad, "", title);
    }
    printf("=================================================================================================\n\n");
}

void printDivider() {
    printf("-------------------------------------------------------------------------------------------------\n");
}

void trimString(char *str) {
    if (!str) return;
    /* Trim trailing newline and spaces */
    int len = (int)strlen(str);
    while (len > 0 && (str[len - 1] == '\r' || str[len - 1] == '\n' || isspace((unsigned char)str[len - 1]))) {
        str[len - 1] = '\0';
        len--;
    }
    /* Trim leading spaces */
    char *p = str;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != str) {
        memmove(str, p, strlen(p) + 1);
    }
}

int containsIgnoreCase(const char *haystack, const char *needle) {
    if (!haystack || !needle) return 0;
    if (strlen(needle) == 0) return 1;

    char h[256], n[256];
    size_t i;
    for (i = 0; haystack[i] && i < sizeof(h) - 1; i++) {
        h[i] = (char)tolower((unsigned char)haystack[i]);
    }
    h[i] = '\0';

    for (i = 0; needle[i] && i < sizeof(n) - 1; i++) {
        n[i] = (char)tolower((unsigned char)needle[i]);
    }
    n[i] = '\0';

    return (strstr(h, n) != NULL);
}

void getPasswordInput(char *password, int maxLen) {
    /* If input is piped (e.g. testing or automated input), use standard fgets */
    if (!_isatty(_fileno(stdin))) {
        if (fgets(password, maxLen, stdin) != NULL) {
            trimString(password);
        } else {
            password[0] = '\0';
        }
        return;
    }

    /* Interactive mode with asterisks */
    int i = 0;
    char ch;
    while (1) {
        ch = (char)_getch();
        if (ch == '\r' || ch == '\n') {
            password[i] = '\0';
            printf("\n");
            break;
        } else if (ch == '\b' || ch == 127) {
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else if ((unsigned char)ch >= 32 && (unsigned char)ch <= 126) {
            if (i < maxLen - 1) {
                password[i++] = ch;
                printf("*");
            }
        }
    }
}

int authenticate() {
    char password[32];
    int attempts = 3;

    while (attempts > 0) {
        printHeader("ADMIN AUTHENTICATION");
        printf("  Default credentials: Username = admin | Password = %s\n", ADMIN_PASS);
        printDivider();
        printf("  Enter Admin Password: ");
        fflush(stdout);

        getPasswordInput(password, sizeof(password));

        if (strcmp(password, ADMIN_PASS) == 0) {
            printf("\n  [SUCCESS] Access granted! Loading dashboard...\n");
            Sleep(800);
            return 1;
        } else {
            attempts--;
            printf("\n  [ERROR] Invalid password! Remaining attempts: %d\n", attempts);
            if (attempts > 0) {
                Sleep(1200);
            }
        }
    }
    return 0;
}

void loadBooks() {
    bookCount = 0;
    FILE *fp = fopen(DATA_FILE, "r");
    if (!fp) {
        /* File doesn't exist yet, it will be created upon first save */
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp) != NULL) {
        trimString(line);
        if (strlen(line) == 0) continue;

        Book b;
        char *token = strtok(line, "|");
        if (!token) continue;
        b.id = atoi(token);

        token = strtok(NULL, "|");
        if (!token) continue;
        strncpy(b.title, token, sizeof(b.title) - 1);
        b.title[sizeof(b.title) - 1] = '\0';

        token = strtok(NULL, "|");
        if (!token) continue;
        strncpy(b.author, token, sizeof(b.author) - 1);
        b.author[sizeof(b.author) - 1] = '\0';

        token = strtok(NULL, "|");
        if (!token) continue;
        strncpy(b.category, token, sizeof(b.category) - 1);
        b.category[sizeof(b.category) - 1] = '\0';

        token = strtok(NULL, "|");
        if (!token) continue;
        b.quantity = atoi(token);

        token = strtok(NULL, "|");
        if (!token) continue;
        b.price = (float)atof(token);

        if (bookCount < MAX_BOOKS) {
            books[bookCount++] = b;
        }
    }
    fclose(fp);
}

void saveBooks() {
    FILE *fp = fopen(DATA_FILE, "w");
    if (!fp) {
        printf("\n  [ERROR] Could not open database file '%s' for writing!\n", DATA_FILE);
        return;
    }

    for (int i = 0; i < bookCount; i++) {
        fprintf(fp, "%d|%s|%s|%s|%d|%.2f\n",
                books[i].id,
                books[i].title,
                books[i].author,
                books[i].category,
                books[i].quantity,
                books[i].price);
    }
    fclose(fp);
}

int getNextBookId() {
    if (bookCount == 0) {
        return INITIAL_ID;
    }
    int maxId = books[0].id;
    for (int i = 1; i < bookCount; i++) {
        if (books[i].id > maxId) {
            maxId = books[i].id;
        }
    }
    return (maxId >= INITIAL_ID) ? (maxId + 1) : INITIAL_ID;
}

int findBookIndexById(int id) {
    for (int i = 0; i < bookCount; i++) {
        if (books[i].id == id) {
            return i;
        }
    }
    return -1;
}

void printTableHeader() {
    printf("+------+------------------------------+--------------------+--------------------+------+------------+\n");
    printf("| %-4s | %-28s | %-18s | %-18s | %-4s | %-10s |\n", "ID", "BOOK TITLE", "AUTHOR", "CATEGORY", "QTY", "PRICE ($)");
    printf("+------+------------------------------+--------------------+--------------------+------+------------+\n");
}

void displayBookTableRow(const Book *b) {
    printf("| %-4d | %-28.28s | %-18.18s | %-18.18s | %4d | %10.2f |\n",
           b->id, b->title, b->author, b->category, b->quantity, b->price);
}

void printTableFooter() {
    printf("+------+------------------------------+--------------------+--------------------+------+------------+\n");
}

void showBooksList() {
    printHeader("CATALOG: ALL BOOKS IN LIBRARY");

    if (bookCount == 0) {
        printf("  [EMPTY] No books are currently registered in the system.\n");
        printf("  Use Option [1] from the main menu to add books.\n");
        pauseScreen();
        return;
    }

    printTableHeader();
    int totalStock = 0;
    float totalValuation = 0.0f;

    for (int i = 0; i < bookCount; i++) {
        displayBookTableRow(&books[i]);
        totalStock += books[i].quantity;
        totalValuation += (books[i].quantity * books[i].price);
    }
    printTableFooter();

    printf("\n  Summary:\n");
    printf("  - Total Unique Titles : %d\n", bookCount);
    printf("  - Total Book Copies   : %d copies\n", totalStock);
    printf("  - Inventory Valuation : $%.2f\n", totalValuation);

    pauseScreen();
}

void addBook() {
    printHeader("ADD NEW BOOK");

    if (bookCount >= MAX_BOOKS) {
        printf("  [ERROR] Database limit reached (%d books). Cannot add more.\n", MAX_BOOKS);
        pauseScreen();
        return;
    }

    Book b;
    b.id = getNextBookId();
    printf("  Auto-Generated Book ID: [%d]\n", b.id);
    printDivider();

    char buffer[256];

    /* Book Title */
    while (1) {
        printf("  Enter Book Title    : ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
        trimString(buffer);
        if (strlen(buffer) == 0) {
            printf("  [!] Title cannot be empty. Please enter a valid title.\n");
            continue;
        }
        /* Replace delimiter if user typed | */
        for (size_t i = 0; i < strlen(buffer); i++) {
            if (buffer[i] == '|') buffer[i] = '-';
        }
        strncpy(b.title, buffer, sizeof(b.title) - 1);
        b.title[sizeof(b.title) - 1] = '\0';
        break;
    }

    /* Book Author */
    while (1) {
        printf("  Enter Author Name   : ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
        trimString(buffer);
        if (strlen(buffer) == 0) {
            printf("  [!] Author cannot be empty. Please enter an author name.\n");
            continue;
        }
        for (size_t i = 0; i < strlen(buffer); i++) {
            if (buffer[i] == '|') buffer[i] = '-';
        }
        strncpy(b.author, buffer, sizeof(b.author) - 1);
        b.author[sizeof(b.author) - 1] = '\0';
        break;
    }

    /* Book Category */
    while (1) {
        printf("  Enter Category/Genre: ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
        trimString(buffer);
        if (strlen(buffer) == 0) {
            printf("  [!] Category cannot be empty. (e.g., Fiction, Science, CS).\n");
            continue;
        }
        for (size_t i = 0; i < strlen(buffer); i++) {
            if (buffer[i] == '|') buffer[i] = '-';
        }
        strncpy(b.category, buffer, sizeof(b.category) - 1);
        b.category[sizeof(b.category) - 1] = '\0';
        break;
    }

    /* Quantity */
    while (1) {
        printf("  Enter Quantity      : ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
        trimString(buffer);
        char *endptr;
        long q = strtol(buffer, &endptr, 10);
        if (endptr != buffer && *endptr == '\0' && q > 0 && q <= 10000) {
            b.quantity = (int)q;
            break;
        }
        printf("  [!] Please enter a valid quantity (1 - 10000).\n");
    }

    /* Price */
    while (1) {
        printf("  Enter Price ($)     : ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
        trimString(buffer);
        char *endptr;
        float p = strtof(buffer, &endptr);
        if (endptr != buffer && *endptr == '\0' && p >= 0.0f) {
            b.price = p;
            break;
        }
        printf("  [!] Please enter a valid price (e.g. 29.99).\n");
    }

    /* Add to array and persist */
    books[bookCount++] = b;
    saveBooks();

    printf("\n  [SUCCESS] Book '%s' (ID: %d) has been added successfully!\n", b.title, b.id);
    pauseScreen();
}

void updateBook() {
    printHeader("UPDATE BOOK DETAILS");

    if (bookCount == 0) {
        printf("  [EMPTY] No books available to update.\n");
        pauseScreen();
        return;
    }

    char buffer[256];
    printf("  Enter Book ID to Update: ");
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
    trimString(buffer);
    int id = atoi(buffer);

    int idx = findBookIndexById(id);
    if (idx == -1) {
        printf("\n  [NOT FOUND] No book exists with ID %d.\n", id);
        pauseScreen();
        return;
    }

    Book *b = &books[idx];
    printf("\n  Current Book Details:\n");
    printDivider();
    printf("  ID       : %d\n", b->id);
    printf("  Title    : %s\n", b->title);
    printf("  Author   : %s\n", b->author);
    printf("  Category : %s\n", b->category);
    printf("  Quantity : %d\n", b->quantity);
    printf("  Price    : $%.2f\n", b->price);
    printDivider();
    printf("  [Tip: Press Enter to keep the current value unchanged]\n\n");

    /* Update Title */
    printf("  New Title [%s]: ", b->title);
    if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        trimString(buffer);
        if (strlen(buffer) > 0) {
            for (size_t i = 0; i < strlen(buffer); i++) {
                if (buffer[i] == '|') buffer[i] = '-';
            }
            strncpy(b->title, buffer, sizeof(b->title) - 1);
            b->title[sizeof(b->title) - 1] = '\0';
        }
    }

    /* Update Author */
    printf("  New Author [%s]: ", b->author);
    if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        trimString(buffer);
        if (strlen(buffer) > 0) {
            for (size_t i = 0; i < strlen(buffer); i++) {
                if (buffer[i] == '|') buffer[i] = '-';
            }
            strncpy(b->author, buffer, sizeof(b->author) - 1);
            b->author[sizeof(b->author) - 1] = '\0';
        }
    }

    /* Update Category */
    printf("  New Category [%s]: ", b->category);
    if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        trimString(buffer);
        if (strlen(buffer) > 0) {
            for (size_t i = 0; i < strlen(buffer); i++) {
                if (buffer[i] == '|') buffer[i] = '-';
            }
            strncpy(b->category, buffer, sizeof(b->category) - 1);
            b->category[sizeof(b->category) - 1] = '\0';
        }
    }

    /* Update Quantity */
    while (1) {
        printf("  New Quantity [%d]: ", b->quantity);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) break;
        trimString(buffer);
        if (strlen(buffer) == 0) break; /* Keep current */
        char *endptr;
        long q = strtol(buffer, &endptr, 10);
        if (endptr != buffer && *endptr == '\0' && q >= 0 && q <= 10000) {
            b->quantity = (int)q;
            break;
        }
        printf("  [!] Please enter a valid quantity (0 - 10000).\n");
    }

    /* Update Price */
    while (1) {
        printf("  New Price ($) [%.2f]: ", b->price);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) break;
        trimString(buffer);
        if (strlen(buffer) == 0) break; /* Keep current */
        char *endptr;
        float p = strtof(buffer, &endptr);
        if (endptr != buffer && *endptr == '\0' && p >= 0.0f) {
            b->price = p;
            break;
        }
        printf("  [!] Please enter a valid price (e.g. 19.99).\n");
    }

    /* Persist updates */
    saveBooks();
    printf("\n  [SUCCESS] Book ID %d updated successfully!\n", b->id);
    pauseScreen();
}

void deleteBook() {
    printHeader("DELETE BOOK RECORD");

    if (bookCount == 0) {
        printf("  [EMPTY] No books available to delete.\n");
        pauseScreen();
        return;
    }

    char buffer[64];
    printf("  Enter Book ID to Delete: ");
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
    trimString(buffer);
    int id = atoi(buffer);

    int idx = findBookIndexById(id);
    if (idx == -1) {
        printf("\n  [NOT FOUND] No book exists with ID %d.\n", id);
        pauseScreen();
        return;
    }

    Book *b = &books[idx];
    printf("\n  Target Book for Deletion:\n");
    printDivider();
    printf("  ID       : %d\n", b->id);
    printf("  Title    : %s\n", b->title);
    printf("  Author   : %s\n", b->author);
    printf("  Category : %s\n", b->category);
    printf("  Quantity : %d\n", b->quantity);
    printf("  Price    : $%.2f\n", b->price);
    printDivider();

    printf("  Are you sure you want to permanently delete this record? (y/N): ");
    if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        trimString(buffer);
        if (buffer[0] == 'y' || buffer[0] == 'Y') {
            /* Shift elements to remove */
            for (int i = idx; i < bookCount - 1; i++) {
                books[i] = books[i + 1];
            }
            bookCount--;
            saveBooks();
            printf("\n  [DELETED] Book ID %d has been permanently removed.\n", id);
        } else {
            printf("\n  [CANCELLED] Deletion cancelled by user.\n");
        }
    }
    pauseScreen();
}

void searchById() {
    printHeader("SEARCH BOOK BY ID");

    char buffer[64];
    printf("  Enter Book ID to search: ");
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
    trimString(buffer);
    int id = atoi(buffer);

    int idx = findBookIndexById(id);
    if (idx == -1) {
        printf("\n  [NOT FOUND] No book found with ID: %d\n", id);
    } else {
        printf("\n  [MATCH FOUND]\n");
        printTableHeader();
        displayBookTableRow(&books[idx]);
        printTableFooter();
    }
    pauseScreen();
}

void searchByName() {
    printHeader("SEARCH BOOK BY TITLE / NAME");

    char query[128];
    printf("  Enter Title or Keyword to search: ");
    if (fgets(query, sizeof(query), stdin) == NULL) return;
    trimString(query);

    if (strlen(query) == 0) {
        printf("\n  [!] Search query cannot be blank.\n");
        pauseScreen();
        return;
    }

    int matchCount = 0;
    for (int i = 0; i < bookCount; i++) {
        if (containsIgnoreCase(books[i].title, query) || containsIgnoreCase(books[i].author, query)) {
            if (matchCount == 0) {
                printf("\n  Search Results for \"%s\":\n", query);
                printTableHeader();
            }
            displayBookTableRow(&books[i]);
            matchCount++;
        }
    }

    if (matchCount > 0) {
        printTableFooter();
        printf("\n  Total matching results: %d\n", matchCount);
    } else {
        printf("\n  [NO MATCH] No books found matching \"%s\".\n", query);
    }

    pauseScreen();
}

void searchBook() {
    while (1) {
        printHeader("SEARCH BOOK CATALOG");
        printf("  +-------------------------------------------------------+\n");
        printf("  |                     SEARCH OPTIONS                    |\n");
        printf("  +-------------------------------------------------------+\n");
        printf("  |  [1] Search by Book ID                                |\n");
        printf("  |  [2] Search by Book Title / Author Keyword            |\n");
        printf("  |  [3] Return to Main Menu                              |\n");
        printf("  +-------------------------------------------------------+\n\n");
        printf("  Select search option (1-3): ");

        char buffer[32];
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
        trimString(buffer);
        int choice = atoi(buffer);

        switch (choice) {
            case 1:
                searchById();
                break;
            case 2:
                searchByName();
                break;
            case 3:
                return;
            default:
                printf("\n  [!] Invalid selection! Please enter 1, 2, or 3.\n");
                Sleep(800);
                break;
        }
    }
}

void showHelp() {
    printHeader("HELP & USER GUIDE");

    printf("  OVERVIEW:\n");
    printf("  This Library Management System is designed to manage book inventories\n");
    printf("  with persistent text-file database storage ('%s').\n\n", DATA_FILE);

    printf("  KEY FEATURES & WORKFLOW:\n");
    printf("  1. Add Book:\n");
    printf("     - Automatically increments IDs starting from %d.\n", INITIAL_ID);
    printf("     - Enter Title, Author, Category, Quantity, and Price.\n");
    printf("     - All spaces and strings are safely preserved in the database.\n\n");

    printf("  2. Show Books List:\n");
    printf("     - Displays all books in a neat, aligned ASCII tabular layout.\n");
    printf("     - Computes total unique titles, total copies, and stock valuation.\n\n");

    printf("  3. Update Book:\n");
    printf("     - Edit any existing book by its unique ID.\n");
    printf("     - Press [Enter] on any field to keep its existing value unchanged.\n\n");

    printf("  4. Delete Book:\n");
    printf("     - Deletes a book record with mandatory (y/n) confirmation.\n\n");

    printf("  5. Search Book:\n");
    printf("     - Search by exact Book ID, or case-insensitive keyword search across\n");
    printf("       titles and authors.\n\n");

    printf("  SECURITY & DATA INTEGRITY:\n");
    printf("  - Default Admin Password: '%s'\n", ADMIN_PASS);
    printf("  - Data is saved automatically after every Add, Update, or Delete operation.\n");
    printf("  - Database Format: ID|Title|Author|Category|Quantity|Price\n");

    printDivider();
    pauseScreen();
}

void menu() {
    char buffer[32];
    int choice;

    while (1) {
        printHeader("MAIN MENU");
        printf("  +-------------------------------------------------------------------------------------+\n");
        printf("  |                                  NAVIGATION MENU                                    |\n");
        printf("  +-------------------------------------------------------------------------------------+\n");
        printf("  |  [1] Add Book                                                                       |\n");
        printf("  |  [2] Show Books List                                                                |\n");
        printf("  |  [3] Update Book                                                                    |\n");
        printf("  |  [4] Delete Book                                                                    |\n");
        printf("  |  [5] Search Book (by ID or Title/Author)                                            |\n");
        printf("  |  [6] Help & Guide                                                                   |\n");
        printf("  |  [7] Exit                                                                           |\n");
        printf("  +-------------------------------------------------------------------------------------+\n\n");
        printf("  Enter your choice (1-7): ");

        if (fgets(buffer, sizeof(buffer), stdin) == NULL) break;
        trimString(buffer);
        choice = atoi(buffer);

        switch (choice) {
            case 1:
                addBook();
                break;
            case 2:
                showBooksList();
                break;
            case 3:
                updateBook();
                break;
            case 4:
                deleteBook();
                break;
            case 5:
                searchBook();
                break;
            case 6:
                showHelp();
                break;
            case 7:
                printHeader("EXITING SYSTEM");
                printf("  Thank you for using the Library Management System!\n");
                printf("  All database records are securely saved.\n\n");
                printf("  Have a great day!\n\n");
                Sleep(1000);
                exit(0);
                break;
            default:
                printf("\n  [!] Invalid selection! Please enter a number between 1 and 7.\n");
                Sleep(800);
                break;
        }
    }
}