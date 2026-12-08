#define __USE_MINGW_ANSI_STDIO 1

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#include <io.h>
#include <windows.h>
#define IS_ATTY_FD(fd) _isatty(fd)
#define FD_STDIN 0
#define FD_STDOUT 1
#else
#include <unistd.h>
#define IS_ATTY_FD(fd) isatty(fd)
#define FD_STDIN STDIN_FILENO
#define FD_STDOUT STDOUT_FILENO
#endif

#define ACCOUNTS_FILE "accounts.txt"
#define TRANSACTIONS_FILE "transactions.txt"
#define INITIAL_ACCOUNT_NO 100001
#define PIN_LENGTH 4
#define MAX_PIN_ATTEMPTS 3
#define MAX_AMOUNT_CENTS 100000000000LL /* $1,000,000,000.00 */

typedef struct {
  int accountNumber;
  char holderName[80];
  char accountType[16];
  char phone[24];
  char pin[8];
  long long balanceCents;
  char createdAt[24];
} Account;

typedef struct {
  long long txId;
  int accountNumber;
  char timestamp[24];
  char type[16];
  long long amountCents;
  long long balanceAfterCents;
  int relatedAccount;
  char description[96];
} Transaction;

typedef struct {
  Account *accounts;
  size_t accountCount;
  size_t accountCapacity;
  int nextAccountNumber;

  Transaction *transactions;
  size_t txCount;
  size_t txCapacity;
  long long nextTxId;
} BankState;

/* -------------------------------------------------------------------------- */
/* Console & String Utilities                                                 */
/* -------------------------------------------------------------------------- */

static void clearScreen(void) {
  if (!IS_ATTY_FD(FD_STDOUT)) {
    return;
  }
#ifdef _WIN32
  system("cls");
#else
  printf("\033[2J\033[H");
#endif
}

static void pauseScreen(void) {
  if (!IS_ATTY_FD(FD_STDIN)) {
    return;
  }
  printf("\nPress [Enter] to continue...");
  fflush(stdout);
  int c;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}

static void printDivider(void) {
  printf("-------------------------------------------------------------------------------------------------\n");
}

static void printHeader(const char *subtitle, size_t activeAccounts) {
  clearScreen();
  printf("=================================================================================================\n");
  printf("                                   BANKING MANAGEMENT SYSTEM                                     \n");
  if (subtitle != NULL && subtitle[0] != '\0') {
    int len = (int)strlen(subtitle);
    int pad = (97 - len) / 2;
    if (pad < 0) {
      pad = 0;
    }
    printf("%*s%s\n", pad, "", subtitle);
  }
  printf("                                    Active Accounts: %-5lu                                       \n",
         (unsigned long)activeAccounts);
  printf("=================================================================================================\n\n");
}

static void trimString(char *str) {
  if (str == NULL) {
    return;
  }
  size_t len = strlen(str);
  while (len > 0 && isspace((unsigned char)str[len - 1])) {
    str[len - 1] = '\0';
    len--;
  }
  char *start = str;
  while (*start != '\0' && isspace((unsigned char)*start)) {
    start++;
  }
  if (start != str) {
    memmove(str, start, strlen(start) + 1);
  }
}

static void getCurrentTimestamp(char *buf, size_t size) {
  time_t now = time(NULL);
  struct tm *tmInfo = localtime(&now);
  if (tmInfo != NULL) {
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", tmInfo);
  } else {
    snprintf(buf, size, "1970-01-01 00:00:00");
  }
}

static int containsPipe(const char *str) { return str != NULL && strchr(str, '|') != NULL; }

static int equalsIgnoreCase(const char *a, const char *b) {
  if (a == NULL || b == NULL) {
    return 0;
  }
  while (*a != '\0' && *b != '\0') {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
      return 0;
    }
    a++;
    b++;
  }
  return *a == '\0' && *b == '\0';
}

/* -------------------------------------------------------------------------- */
/* Safe Input & Currency Helpers                                              */
/* -------------------------------------------------------------------------- */

static void discardLineRemainder(void) {
  int c;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}

/* Reads a line cleanly, discarding excess characters if input exceeds size. Returns 0 on EOF. */
static int readLinePrompt(const char *prompt, char *buf, size_t size) {
  if (prompt != NULL) {
    printf("%s", prompt);
    fflush(stdout);
  }
  if (fgets(buf, (int)size, stdin) == NULL) {
    buf[0] = '\0';
    return 0;
  }
  size_t len = strlen(buf);
  if (len == 0 || buf[len - 1] != '\n') {
    if (!feof(stdin)) {
      discardLineRemainder();
    }
  }
  trimString(buf);
  return 1;
}

static int readSanitizedText(const char *prompt, char *buf, size_t size, int allowEmpty) {
  while (1) {
    if (!readLinePrompt(prompt, buf, size)) {
      return 0;
    }
    if (!allowEmpty && buf[0] == '\0') {
      printf("Input cannot be empty. Please try again.\n");
      continue;
    }
    if (containsPipe(buf)) {
      printf("The '|' character is reserved and cannot be used. Please try again.\n");
      continue;
    }
    return 1;
  }
}

static int isValidPhone(const char *phone) {
  int digitCount = 0;
  for (size_t i = 0; phone[i] != '\0'; i++) {
    unsigned char ch = (unsigned char)phone[i];
    if (isdigit(ch)) {
      digitCount++;
    } else if (ch != '+' && ch != '-' && ch != ' ' && ch != '(' && ch != ')') {
      return 0;
    }
  }
  return digitCount >= 7 && digitCount <= 15;
}

static int readIntInRange(const char *prompt, int min, int max, int *outValue) {
  char buf[64];
  while (1) {
    if (!readLinePrompt(prompt, buf, sizeof(buf))) {
      return 0;
    }
    if (buf[0] == '\0') {
      printf("Please enter a number between %d and %d.\n", min, max);
      continue;
    }
    char *endPtr = NULL;
    long val = strtol(buf, &endPtr, 10);
    if (endPtr == buf || *endPtr != '\0' || val < min || val > max) {
      printf("Invalid input. Please enter a number between %d and %d.\n", min, max);
      continue;
    }
    *outValue = (int)val;
    return 1;
  }
}

static int askYesNo(const char *prompt, int *outYes) {
  char buf[32];
  while (1) {
    if (!readLinePrompt(prompt, buf, sizeof(buf))) {
      return 0;
    }
    if (buf[0] != '\0') {
      char ch = (char)tolower((unsigned char)buf[0]);
      if ((ch == 'y' || ch == 'n') && buf[1] == '\0') {
        *outYes = (ch == 'y');
        return 1;
      }
      if (equalsIgnoreCase(buf, "yes")) {
        *outYes = 1;
        return 1;
      }
      if (equalsIgnoreCase(buf, "no")) {
        *outYes = 0;
        return 1;
      }
    }
    printf("Please enter 'y' for yes or 'n' for no.\n");
  }
}

static int isValidPin(const char *pin) {
  if (strlen(pin) != PIN_LENGTH) {
    return 0;
  }
  for (int i = 0; i < PIN_LENGTH; i++) {
    if (!isdigit((unsigned char)pin[i])) {
      return 0;
    }
  }
  return 1;
}

static int readMaskedPinRaw(const char *prompt, char *pinOut, size_t size) {
  printf("%s", prompt);
  fflush(stdout);

#ifdef _WIN32
  if (IS_ATTY_FD(FD_STDIN)) {
    size_t idx = 0;
    while (1) {
      int ch = _getch();
      if (ch == '\r' || ch == '\n') {
        pinOut[idx] = '\0';
        printf("\n");
        return 1;
      }
      if (ch == '\b' || ch == 127) {
        if (idx > 0) {
          idx--;
          printf("\b \b");
          fflush(stdout);
        }
      } else if (ch == 0 || ch == 224) {
        /* Consume extended key scan code so it does not pollute PIN buffer */
        (void)_getch();
      } else if (idx + 1 < size && isprint((unsigned char)ch)) {
        pinOut[idx++] = (char)ch;
        printf("*");
        fflush(stdout);
      }
    }
  }
#endif
  return readLinePrompt(NULL, pinOut, size);
}

static int readPinInput(const char *prompt, char *pinOut, size_t size) {
  while (1) {
    char buf[32];
    if (!readMaskedPinRaw(prompt, buf, sizeof(buf))) {
      return 0;
    }
    if (!isValidPin(buf)) {
      printf("PIN must be exactly %d numeric digits (e.g., 1234).\n", PIN_LENGTH);
      continue;
    }
    snprintf(pinOut, size, "%s", buf);
    return 1;
  }
}

/* Parses a non-negative decimal amount string (up to 2 decimal places) into exact cents. */
static int parseMoneyToCents(const char *str, long long *outCents) {
  if (str == NULL) {
    return 0;
  }
  char buf[64];
  snprintf(buf, sizeof(buf), "%s", str);
  trimString(buf);

  const char *p = buf;
  if (*p == '$') {
    p++;
  }
  if (*p == '\0') {
    return 0;
  }

  long long dollars = 0;
  int hasWholeDigits = 0;
  while (isdigit((unsigned char)*p)) {
    hasWholeDigits = 1;
    int digit = *p - '0';
    if (dollars > (MAX_AMOUNT_CENTS / 100 - digit) / 10) {
      return 0;
    }
    dollars = dollars * 10 + digit;
    p++;
  }

  long long cents = 0;
  if (*p == '.') {
    p++;
    if (!isdigit((unsigned char)*p)) {
      return 0;
    }
    cents = (*p - '0') * 10;
    p++;
    if (isdigit((unsigned char)*p)) {
      cents += (*p - '0');
      p++;
    }
    if (*p != '\0') {
      return 0;
    }
  } else if (*p != '\0' || !hasWholeDigits) {
    return 0;
  }

  long long total = dollars * 100 + cents;
  if (total > MAX_AMOUNT_CENTS) {
    return 0;
  }
  *outCents = total;
  return 1;
}

static int readAmountCents(const char *prompt, int allowZero, long long maxCents, long long *outCents) {
  char buf[64];
  while (1) {
    if (!readLinePrompt(prompt, buf, sizeof(buf))) {
      return 0;
    }
    long long cents = 0;
    if (!parseMoneyToCents(buf, &cents)) {
      printf("Invalid amount. Enter a positive value with up to 2 decimal places (e.g., 250.50).\n");
      continue;
    }
    if (!allowZero && cents == 0) {
      printf("Amount must be greater than $0.00.\n");
      continue;
    }
    if (cents > maxCents) {
      printf("Amount exceeds maximum allowed limit.\n");
      continue;
    }
    *outCents = cents;
    return 1;
  }
}

static void formatInt64(long long val, char *buf, size_t size) {
  if (size == 0) {
    return;
  }
  unsigned long long absVal = val < 0 ? (unsigned long long)(-(val + 1)) + 1ULL : (unsigned long long)val;
  char rev[32];
  int len = 0;
  if (absVal == 0) {
    rev[len++] = '0';
  } else {
    while (absVal > 0 && len < (int)sizeof(rev)) {
      rev[len++] = (char)('0' + (int)(absVal % 10ULL));
      absVal /= 10ULL;
    }
  }
  size_t pos = 0;
  if (val < 0 && pos + 1 < size) {
    buf[pos++] = '-';
  }
  for (int i = len - 1; i >= 0 && pos + 1 < size; i--) {
    buf[pos++] = rev[i];
  }
  buf[pos] = '\0';
}

static void formatPlainDecimal(long long cents, char *buf, size_t size) {
  long long absCents = cents < 0 ? -cents : cents;
  char wholeStr[32];
  formatInt64(absCents / 100, wholeStr, sizeof(wholeStr));
  int rem = (int)(absCents % 100);
  if (cents < 0) {
    snprintf(buf, size, "-%s.%02d", wholeStr, rem);
  } else {
    snprintf(buf, size, "%s.%02d", wholeStr, rem);
  }
}

static void formatMoney(long long cents, char *buf, size_t size) {
  long long absCents = cents < 0 ? -cents : cents;
  long long dollars = absCents / 100;
  int rem = (int)(absCents % 100);

  char revDigits[32];
  int dLen = 0;
  if (dollars == 0) {
    revDigits[dLen++] = '0';
  } else {
    while (dollars > 0 && dLen < (int)sizeof(revDigits) - 1) {
      revDigits[dLen++] = (char)('0' + (dollars % 10));
      dollars /= 10;
    }
  }

  char withCommas[48];
  int wLen = 0;
  for (int i = dLen - 1; i >= 0; i--) {
    withCommas[wLen++] = revDigits[i];
    if (i > 0 && i % 3 == 0) {
      withCommas[wLen++] = ',';
    }
  }
  withCommas[wLen] = '\0';

  if (cents < 0) {
    snprintf(buf, size, "-$%s.%02d", withCommas, rem);
  } else {
    snprintf(buf, size, "$%s.%02d", withCommas, rem);
  }
}

/* -------------------------------------------------------------------------- */
/* Bank State & Persistence                                                   */
/* -------------------------------------------------------------------------- */

static int addAccountToList(BankState *bank, const Account *acct) {
  if (bank->accountCount == bank->accountCapacity) {
    size_t newCap = bank->accountCapacity == 0 ? 16 : bank->accountCapacity * 2;
    Account *resized = (Account *)realloc(bank->accounts, newCap * sizeof(Account));
    if (resized == NULL) {
      return 0;
    }
    bank->accounts = resized;
    bank->accountCapacity = newCap;
  }
  bank->accounts[bank->accountCount++] = *acct;
  return 1;
}

static int addTransactionToList(BankState *bank, const Transaction *tx) {
  if (bank->txCount == bank->txCapacity) {
    size_t newCap = bank->txCapacity == 0 ? 32 : bank->txCapacity * 2;
    Transaction *resized = (Transaction *)realloc(bank->transactions, newCap * sizeof(Transaction));
    if (resized == NULL) {
      return 0;
    }
    bank->transactions = resized;
    bank->txCapacity = newCap;
  }
  bank->transactions[bank->txCount++] = *tx;
  return 1;
}

static int splitPipeLine(char *line, char *fields[], int maxFields) {
  int count = 0;
  char *cursor = line;
  while (count < maxFields) {
    fields[count++] = cursor;
    char *sep = strchr(cursor, '|');
    if (sep == NULL) {
      break;
    }
    *sep = '\0';
    cursor = sep + 1;
  }
  return count;
}

static int replaceFileAtomically(const char *tempPath, const char *targetPath) {
  remove(targetPath);
  if (rename(tempPath, targetPath) != 0) {
    return 0;
  }
  return 1;
}

static int saveAccounts(const BankState *bank) {
  char tempFile[64];
  snprintf(tempFile, sizeof(tempFile), "%s.tmp", ACCOUNTS_FILE);
  FILE *fp = fopen(tempFile, "w");
  if (fp == NULL) {
    printf("[ERROR] Could not save accounts to '%s'.\n", ACCOUNTS_FILE);
    return 0;
  }

  fprintf(fp, "NEXT_ACCOUNT|%d\n", bank->nextAccountNumber);
  for (size_t i = 0; i < bank->accountCount; i++) {
    const Account *a = &bank->accounts[i];
    char balStr[32];
    formatPlainDecimal(a->balanceCents, balStr, sizeof(balStr));
    fprintf(fp, "%d|%s|%s|%s|%s|%s|%s\n", a->accountNumber, a->holderName, a->accountType, a->phone, a->pin, balStr,
            a->createdAt);
  }

  if (fclose(fp) != 0 || !replaceFileAtomically(tempFile, ACCOUNTS_FILE)) {
    printf("[ERROR] Failed to finalize '%s'.\n", ACCOUNTS_FILE);
    return 0;
  }
  return 1;
}

static int saveTransactions(const BankState *bank) {
  char tempFile[64];
  snprintf(tempFile, sizeof(tempFile), "%s.tmp", TRANSACTIONS_FILE);
  FILE *fp = fopen(tempFile, "w");
  if (fp == NULL) {
    printf("[ERROR] Could not save transactions to '%s'.\n", TRANSACTIONS_FILE);
    return 0;
  }

  char nextTxStr[32];
  formatInt64(bank->nextTxId, nextTxStr, sizeof(nextTxStr));
  fprintf(fp, "NEXT_TX|%s\n", nextTxStr);
  for (size_t i = 0; i < bank->txCount; i++) {
    const Transaction *t = &bank->transactions[i];
    char txIdStr[32];
    char amtStr[32];
    char balStr[32];
    formatInt64(t->txId, txIdStr, sizeof(txIdStr));
    formatPlainDecimal(t->amountCents, amtStr, sizeof(amtStr));
    formatPlainDecimal(t->balanceAfterCents, balStr, sizeof(balStr));
    fprintf(fp, "%s|%d|%s|%s|%s|%s|%d|%s\n", txIdStr, t->accountNumber, t->timestamp, t->type, amtStr, balStr,
            t->relatedAccount, t->description);
  }

  if (fclose(fp) != 0 || !replaceFileAtomically(tempFile, TRANSACTIONS_FILE)) {
    printf("[ERROR] Failed to finalize '%s'.\n", TRANSACTIONS_FILE);
    return 0;
  }
  return 1;
}

static void loadAccounts(BankState *bank) {
  FILE *fp = fopen(ACCOUNTS_FILE, "r");
  if (fp == NULL) {
    return;
  }

  char line[512];
  while (fgets(line, sizeof(line), fp) != NULL) {
    trimString(line);
    if (line[0] == '\0') {
      continue;
    }

    char *fields[8];
    int n = splitPipeLine(line, fields, 8);
    if (n == 2 && strcmp(fields[0], "NEXT_ACCOUNT") == 0) {
      int nextId = atoi(fields[1]);
      if (nextId > bank->nextAccountNumber) {
        bank->nextAccountNumber = nextId;
      }
      continue;
    }
    if (n != 7) {
      continue;
    }

    Account acct;
    memset(&acct, 0, sizeof(acct));
    acct.accountNumber = atoi(fields[0]);
    snprintf(acct.holderName, sizeof(acct.holderName), "%s", fields[1]);
    snprintf(acct.accountType, sizeof(acct.accountType), "%s", fields[2]);
    snprintf(acct.phone, sizeof(acct.phone), "%s", fields[3]);
    snprintf(acct.pin, sizeof(acct.pin), "%s", fields[4]);
    if (!parseMoneyToCents(fields[5], &acct.balanceCents)) {
      continue;
    }
    snprintf(acct.createdAt, sizeof(acct.createdAt), "%s", fields[6]);

    if (acct.accountNumber > 0) {
      addAccountToList(bank, &acct);
      if (acct.accountNumber >= bank->nextAccountNumber) {
        bank->nextAccountNumber = acct.accountNumber + 1;
      }
    }
  }

  fclose(fp);
}

static void loadTransactions(BankState *bank) {
  FILE *fp = fopen(TRANSACTIONS_FILE, "r");
  if (fp == NULL) {
    return;
  }

  char line[512];
  while (fgets(line, sizeof(line), fp) != NULL) {
    trimString(line);
    if (line[0] == '\0') {
      continue;
    }

    char *fields[10];
    int n = splitPipeLine(line, fields, 10);
    if (n == 2 && strcmp(fields[0], "NEXT_TX") == 0) {
      long long nextId = strtoll(fields[1], NULL, 10);
      if (nextId > bank->nextTxId) {
        bank->nextTxId = nextId;
      }
      continue;
    }
    if (n != 8) {
      continue;
    }

    Transaction tx;
    memset(&tx, 0, sizeof(tx));
    tx.txId = strtoll(fields[0], NULL, 10);
    tx.accountNumber = atoi(fields[1]);
    snprintf(tx.timestamp, sizeof(tx.timestamp), "%s", fields[2]);
    snprintf(tx.type, sizeof(tx.type), "%s", fields[3]);
    if (!parseMoneyToCents(fields[4], &tx.amountCents) || !parseMoneyToCents(fields[5], &tx.balanceAfterCents)) {
      continue;
    }
    tx.relatedAccount = atoi(fields[6]);
    snprintf(tx.description, sizeof(tx.description), "%s", fields[7]);

    if (tx.txId > 0) {
      addTransactionToList(bank, &tx);
      if (tx.txId >= bank->nextTxId) {
        bank->nextTxId = tx.txId + 1;
      }
      if (tx.accountNumber >= bank->nextAccountNumber) {
        bank->nextAccountNumber = tx.accountNumber + 1;
      }
    }
  }

  fclose(fp);
}

static void initBankState(BankState *bank) {
  memset(bank, 0, sizeof(*bank));
  bank->nextAccountNumber = INITIAL_ACCOUNT_NO;
  bank->nextTxId = 1;
  loadAccounts(bank);
  loadTransactions(bank);
}

static void freeBankState(BankState *bank) {
  free(bank->accounts);
  free(bank->transactions);
  memset(bank, 0, sizeof(*bank));
}

static long long recordTransaction(BankState *bank, int accountNumber, const char *type, long long amountCents,
                                   long long balanceAfterCents, int relatedAccount, const char *description) {
  Transaction tx;
  memset(&tx, 0, sizeof(tx));
  tx.txId = bank->nextTxId++;
  tx.accountNumber = accountNumber;
  getCurrentTimestamp(tx.timestamp, sizeof(tx.timestamp));
  snprintf(tx.type, sizeof(tx.type), "%s", type);
  tx.amountCents = amountCents;
  tx.balanceAfterCents = balanceAfterCents;
  tx.relatedAccount = relatedAccount;
  snprintf(tx.description, sizeof(tx.description), "%s", description);

  if (!addTransactionToList(bank, &tx)) {
    printf("[ERROR] Memory allocation failed while recording transaction.\n");
    return -1;
  }
  saveTransactions(bank);
  return tx.txId;
}

/* -------------------------------------------------------------------------- */
/* Account Lookup & Shared Presentation Helpers                               */
/* -------------------------------------------------------------------------- */

static int findAccountIndex(const BankState *bank, int accountNumber) {
  for (size_t i = 0; i < bank->accountCount; i++) {
    if (bank->accounts[i].accountNumber == accountNumber) {
      return (int)i;
    }
  }
  return -1;
}

static void printAccountSummary(const Account *acct) {
  char balBuf[48];
  formatMoney(acct->balanceCents, balBuf, sizeof(balBuf));
  printDivider();
  printf("  Account Number : %d\n", acct->accountNumber);
  printf("  Account Holder : %s\n", acct->holderName);
  printf("  Account Type   : %s\n", acct->accountType);
  printf("  Phone Number   : %s\n", acct->phone);
  printf("  Opened On      : %s\n", acct->createdAt);
  printf("  Current Balance: %s\n", balBuf);
  printDivider();
}

/* Prompts for account number (0 cancels) and verifies 4-digit PIN. Returns 1 on success, 0 on cancel/failure. */
static int verifyAccountAndPin(const BankState *bank, const char *acctPrompt, int *outIndex) {
  int acctNo = 0;
  if (!readIntInRange(acctPrompt, 0, 999999999, &acctNo)) {
    return 0;
  }
  if (acctNo == 0) {
    printf("\nOperation cancelled.\n");
    return 0;
  }

  int idx = findAccountIndex(bank, acctNo);
  if (idx < 0) {
    printf("\n[NOT FOUND] No active account found with number %d.\n", acctNo);
    return 0;
  }

  const Account *acct = &bank->accounts[idx];
  for (int attempt = 1; attempt <= MAX_PIN_ATTEMPTS; attempt++) {
    char pinBuf[16];
    if (!readPinInput("Enter 4-digit PIN: ", pinBuf, sizeof(pinBuf))) {
      return 0;
    }
    if (strcmp(pinBuf, acct->pin) == 0) {
      *outIndex = idx;
      return 1;
    }
    int remaining = MAX_PIN_ATTEMPTS - attempt;
    if (remaining > 0) {
      printf("[INVALID PIN] Incorrect PIN. %d attempt(s) remaining.\n", remaining);
    }
  }

  printf("\n[LOCKED] Too many incorrect PIN attempts. Returning to menu.\n");
  return 0;
}

/* -------------------------------------------------------------------------- */
/* Core Banking Operations                                                    */
/* -------------------------------------------------------------------------- */

static void createAccount(BankState *bank) {
  printHeader("CREATE NEW ACCOUNT", bank->accountCount);

  Account acct;
  memset(&acct, 0, sizeof(acct));

  if (!readSanitizedText("Account Holder Name   : ", acct.holderName, sizeof(acct.holderName), 0)) {
    return;
  }

  printf("Account Type:\n");
  printf("  1. Savings\n");
  printf("  2. Current\n");
  int typeChoice = 0;
  if (!readIntInRange("Select Account Type (1-2): ", 1, 2, &typeChoice)) {
    return;
  }
  snprintf(acct.accountType, sizeof(acct.accountType), "%s", typeChoice == 1 ? "Savings" : "Current");

  while (1) {
    if (!readSanitizedText("Phone Number          : ", acct.phone, sizeof(acct.phone), 0)) {
      return;
    }
    if (!isValidPhone(acct.phone)) {
      printf("Invalid phone number. Use 7-15 digits (optional +, -, spaces, parentheses).\n");
      continue;
    }
    break;
  }

  while (1) {
    char confirmPin[8];
    if (!readPinInput("Create 4-digit PIN    : ", acct.pin, sizeof(acct.pin))) {
      return;
    }
    if (!readPinInput("Confirm 4-digit PIN   : ", confirmPin, sizeof(confirmPin))) {
      return;
    }
    if (strcmp(acct.pin, confirmPin) != 0) {
      printf("PINs do not match. Please try again.\n");
      continue;
    }
    break;
  }

  if (!readAmountCents("Initial Deposit ($0+): ", 1, MAX_AMOUNT_CENTS, &acct.balanceCents)) {
    return;
  }

  acct.accountNumber = bank->nextAccountNumber++;
  getCurrentTimestamp(acct.createdAt, sizeof(acct.createdAt));

  if (!addAccountToList(bank, &acct)) {
    printf("\n[ERROR] Could not allocate memory for new account.\n");
    pauseScreen();
    return;
  }

  saveAccounts(bank);
  recordTransaction(bank, acct.accountNumber, "OPEN", acct.balanceCents, acct.balanceCents, 0,
                    acct.balanceCents > 0 ? "Initial deposit" : "Account opened");

  printf("\n[SUCCESS] Account created successfully!\n");
  printAccountSummary(&acct);
  pauseScreen();
}

static void depositAmount(BankState *bank) {
  printHeader("DEPOSIT AMOUNT", bank->accountCount);
  if (bank->accountCount == 0) {
    printf("No active accounts found. Please create an account first.\n");
    pauseScreen();
    return;
  }

  int acctNo = 0;
  if (!readIntInRange("Enter Account Number (0 to cancel): ", 0, 999999999, &acctNo)) {
    return;
  }
  if (acctNo == 0) {
    printf("\nDeposit cancelled.\n");
    pauseScreen();
    return;
  }

  int idx = findAccountIndex(bank, acctNo);
  if (idx < 0) {
    printf("\n[NOT FOUND] No active account found with number %d.\n", acctNo);
    pauseScreen();
    return;
  }

  Account *acct = &bank->accounts[idx];
  printf("\nRecipient Account: %d | Holder: %s (%s)\n", acct->accountNumber, acct->holderName, acct->accountType);

  long long maxDeposit = MAX_AMOUNT_CENTS - acct->balanceCents;
  if (maxDeposit <= 0) {
    printf("\n[LIMIT REACHED] Account has reached the maximum balance limit.\n");
    pauseScreen();
    return;
  }

  long long amountCents = 0;
  if (!readAmountCents("Enter Deposit Amount ($0 to cancel): ", 1, maxDeposit, &amountCents)) {
    return;
  }
  if (amountCents == 0) {
    printf("\nDeposit cancelled.\n");
    pauseScreen();
    return;
  }

  char amtStr[48];
  formatMoney(amountCents, amtStr, sizeof(amtStr));
  printf("Confirm deposit of %s into account %d (%s)? ", amtStr, acct->accountNumber, acct->holderName);
  int confirmed = 0;
  if (!askYesNo("(y/n): ", &confirmed) || !confirmed) {
    printf("\nDeposit cancelled.\n");
    pauseScreen();
    return;
  }

  long long prevBalance = acct->balanceCents;
  acct->balanceCents += amountCents;
  saveAccounts(bank);
  long long txId =
      recordTransaction(bank, acct->accountNumber, "DEPOSIT", amountCents, acct->balanceCents, 0, "Cash deposit");

  char prevStr[48], newStr[48], txIdStr[32];
  formatMoney(prevBalance, prevStr, sizeof(prevStr));
  formatMoney(acct->balanceCents, newStr, sizeof(newStr));
  formatInt64(txId, txIdStr, sizeof(txIdStr));

  printf("\n[SUCCESS] Deposit completed!\n");
  printDivider();
  printf("  Transaction ID  : #%s\n", txIdStr);
  printf("  Account Number  : %d (%s)\n", acct->accountNumber, acct->holderName);
  printf("  Previous Balance: %s\n", prevStr);
  printf("  Deposited Amount: %s\n", amtStr);
  printf("  Updated Balance : %s\n", newStr);
  printDivider();
  pauseScreen();
}

static void withdrawAmount(BankState *bank) {
  printHeader("WITHDRAW AMOUNT", bank->accountCount);
  if (bank->accountCount == 0) {
    printf("No active accounts found. Please create an account first.\n");
    pauseScreen();
    return;
  }

  int idx = -1;
  if (!verifyAccountAndPin(bank, "Enter Account Number (0 to cancel): ", &idx)) {
    pauseScreen();
    return;
  }

  Account *acct = &bank->accounts[idx];
  char balStr[48];
  formatMoney(acct->balanceCents, balStr, sizeof(balStr));
  printf("\nAccount: %d (%s) | Available Balance: %s\n", acct->accountNumber, acct->holderName, balStr);

  if (acct->balanceCents <= 0) {
    printf("\n[INSUFFICIENT FUNDS] Current balance is %s.\n", balStr);
    pauseScreen();
    return;
  }

  long long amountCents = 0;
  while (1) {
    if (!readAmountCents("Enter Withdrawal Amount ($0 to cancel): ", 1, MAX_AMOUNT_CENTS, &amountCents)) {
      return;
    }
    if (amountCents == 0) {
      printf("\nWithdrawal cancelled.\n");
      pauseScreen();
      return;
    }
    if (amountCents > acct->balanceCents) {
      printf("[INSUFFICIENT FUNDS] Requested amount exceeds available balance (%s).\n", balStr);
      continue;
    }
    break;
  }

  long long prevBalance = acct->balanceCents;
  acct->balanceCents -= amountCents;
  saveAccounts(bank);
  long long txId =
      recordTransaction(bank, acct->accountNumber, "WITHDRAW", amountCents, acct->balanceCents, 0, "Cash withdrawal");

  char prevStr[48], amtStr[48], newStr[48], txIdStr[32];
  formatMoney(prevBalance, prevStr, sizeof(prevStr));
  formatMoney(amountCents, amtStr, sizeof(amtStr));
  formatMoney(acct->balanceCents, newStr, sizeof(newStr));
  formatInt64(txId, txIdStr, sizeof(txIdStr));

  printf("\n[SUCCESS] Withdrawal completed!\n");
  printDivider();
  printf("  Transaction ID  : #%s\n", txIdStr);
  printf("  Account Number  : %d (%s)\n", acct->accountNumber, acct->holderName);
  printf("  Previous Balance: %s\n", prevStr);
  printf("  Withdrawn Amount: %s\n", amtStr);
  printf("  Updated Balance : %s\n", newStr);
  printDivider();
  pauseScreen();
}

static void transferAmount(BankState *bank) {
  printHeader("TRANSFER AMOUNT", bank->accountCount);
  if (bank->accountCount < 2) {
    printf("At least 2 active accounts are required to perform a transfer.\n");
    pauseScreen();
    return;
  }

  int srcIdx = -1;
  if (!verifyAccountAndPin(bank, "Enter Source Account Number (0 to cancel): ", &srcIdx)) {
    pauseScreen();
    return;
  }

  Account *src = &bank->accounts[srcIdx];
  char srcBalStr[48];
  formatMoney(src->balanceCents, srcBalStr, sizeof(srcBalStr));
  printf("\nSource Account: %d (%s) | Available Balance: %s\n", src->accountNumber, src->holderName, srcBalStr);

  if (src->balanceCents <= 0) {
    printf("\n[INSUFFICIENT FUNDS] Source account has %s available.\n", srcBalStr);
    pauseScreen();
    return;
  }

  int destNo = 0;
  if (!readIntInRange("Enter Destination Account Number (0 to cancel): ", 0, 999999999, &destNo)) {
    return;
  }
  if (destNo == 0) {
    printf("\nTransfer cancelled.\n");
    pauseScreen();
    return;
  }
  if (destNo == src->accountNumber) {
    printf("\n[INVALID] Source and destination accounts cannot be the same.\n");
    pauseScreen();
    return;
  }

  int destIdx = findAccountIndex(bank, destNo);
  if (destIdx < 0) {
    printf("\n[NOT FOUND] No active destination account found with number %d.\n", destNo);
    pauseScreen();
    return;
  }

  Account *dest = &bank->accounts[destIdx];
  printf("Destination Account: %d | Holder: %s (%s)\n", dest->accountNumber, dest->holderName, dest->accountType);

  long long maxTransfer = MAX_AMOUNT_CENTS - dest->balanceCents;
  if (src->balanceCents < maxTransfer) {
    maxTransfer = src->balanceCents;
  }

  long long amountCents = 0;
  while (1) {
    if (!readAmountCents("Enter Transfer Amount ($0 to cancel): ", 1, MAX_AMOUNT_CENTS, &amountCents)) {
      return;
    }
    if (amountCents == 0) {
      printf("\nTransfer cancelled.\n");
      pauseScreen();
      return;
    }
    if (amountCents > src->balanceCents) {
      printf("[INSUFFICIENT FUNDS] Transfer exceeds available balance (%s).\n", srcBalStr);
      continue;
    }
    if (amountCents > maxTransfer) {
      printf("[LIMIT REACHED] Destination account cannot receive this amount.\n");
      continue;
    }
    break;
  }

  char amtStr[48];
  formatMoney(amountCents, amtStr, sizeof(amtStr));
  printf("Confirm transfer of %s from %d (%s) to %d (%s)? ", amtStr, src->accountNumber, src->holderName,
         dest->accountNumber, dest->holderName);
  int confirmed = 0;
  if (!askYesNo("(y/n): ", &confirmed) || !confirmed) {
    printf("\nTransfer cancelled.\n");
    pauseScreen();
    return;
  }

  src->balanceCents -= amountCents;
  dest->balanceCents += amountCents;
  saveAccounts(bank);

  char outDesc[96], inDesc[96];
  snprintf(outDesc, sizeof(outDesc), "Transfer to #%d (%.40s)", dest->accountNumber, dest->holderName);
  snprintf(inDesc, sizeof(inDesc), "Transfer from #%d (%.40s)", src->accountNumber, src->holderName);

  long long outTxId = recordTransaction(bank, src->accountNumber, "TRANSFER_OUT", amountCents, src->balanceCents,
                                        dest->accountNumber, outDesc);
  long long inTxId = recordTransaction(bank, dest->accountNumber, "TRANSFER_IN", amountCents, dest->balanceCents,
                                       src->accountNumber, inDesc);

  char newSrcBal[48], outTxStr[32], inTxStr[32];
  formatMoney(src->balanceCents, newSrcBal, sizeof(newSrcBal));
  formatInt64(outTxId, outTxStr, sizeof(outTxStr));
  formatInt64(inTxId, inTxStr, sizeof(inTxStr));

  printf("\n[SUCCESS] Transfer completed!\n");
  printDivider();
  printf("  Debit Tx ID     : #%s\n", outTxStr);
  printf("  Credit Tx ID    : #%s\n", inTxStr);
  printf("  From Account    : %d (%s)\n", src->accountNumber, src->holderName);
  printf("  To Account      : %d (%s)\n", dest->accountNumber, dest->holderName);
  printf("  Transfer Amount : %s\n", amtStr);
  printf("  Remaining Bal.  : %s\n", newSrcBal);
  printDivider();
  pauseScreen();
}

static void checkBalance(const BankState *bank) {
  printHeader("CHECK BALANCE", bank->accountCount);
  if (bank->accountCount == 0) {
    printf("No active accounts found. Please create an account first.\n");
    pauseScreen();
    return;
  }

  int idx = -1;
  if (!verifyAccountAndPin(bank, "Enter Account Number (0 to cancel): ", &idx)) {
    pauseScreen();
    return;
  }

  printf("\n");
  printAccountSummary(&bank->accounts[idx]);
  pauseScreen();
}

static int isDebitType(const char *type) {
  return strcmp(type, "WITHDRAW") == 0 || strcmp(type, "TRANSFER_OUT") == 0 || strcmp(type, "CLOSE") == 0;
}

static void renderStatementToStream(FILE *out, const BankState *bank, const Account *acct) {
  char nowStr[24], balStr[48];
  getCurrentTimestamp(nowStr, sizeof(nowStr));
  formatMoney(acct->balanceCents, balStr, sizeof(balStr));

  fprintf(out, "======================================================================================================="
               "========\n");
  fprintf(out, "                                               ACCOUNT STATEMENT                                       "
               "        \n");
  fprintf(out, "======================================================================================================="
               "========\n");
  fprintf(out, "Account Number : %-24d  Account Type    : %s\n", acct->accountNumber, acct->accountType);
  fprintf(out, "Account Holder : %-24s  Phone Number    : %s\n", acct->holderName, acct->phone);
  fprintf(out, "Generated At   : %-24s  Current Balance : %s\n", nowStr, balStr);
  fprintf(out, "-------------------------------------------------------------------------------------------------------"
               "--------\n");
  fprintf(out, "%-4s | %-19s | %-12s | %-24s | %11s | %11s | %12s\n", "TxID", "Date & Time", "Type", "Description",
          "Debit", "Credit", "Balance");
  fprintf(out, "-------------------------------------------------------------------------------------------------------"
               "--------\n");

  long long totalCredits = 0;
  long long totalDebits = 0;
  int count = 0;

  for (size_t i = 0; i < bank->txCount; i++) {
    const Transaction *t = &bank->transactions[i];
    if (t->accountNumber != acct->accountNumber) {
      continue;
    }

    char txIdStr[32], amtStr[32], afterStr[32];
    formatInt64(t->txId, txIdStr, sizeof(txIdStr));
    formatMoney(t->amountCents, amtStr, sizeof(amtStr));
    formatMoney(t->balanceAfterCents, afterStr, sizeof(afterStr));

    const char *debitCol = "-";
    const char *creditCol = "-";
    if (isDebitType(t->type)) {
      debitCol = amtStr;
      totalDebits += t->amountCents;
    } else if (t->amountCents > 0) {
      creditCol = amtStr;
      totalCredits += t->amountCents;
    }

    fprintf(out, "%-4s | %-19s | %-12s | %-24.24s | %11s | %11s | %12s\n", txIdStr, t->timestamp, t->type,
            t->description, debitCol, creditCol, afterStr);
    count++;
  }

  if (count == 0) {
    fprintf(out, "                                      No transactions recorded yet.                                  "
                 "          \n");
  }

  char creditTotalStr[48], debitTotalStr[48];
  formatMoney(totalCredits, creditTotalStr, sizeof(creditTotalStr));
  formatMoney(totalDebits, debitTotalStr, sizeof(debitTotalStr));

  fprintf(out, "-------------------------------------------------------------------------------------------------------"
               "--------\n");
  fprintf(out, "Transactions: %-6d   Total Credits: %-18s   Total Debits: %-18s\n", count, creditTotalStr,
          debitTotalStr);
  fprintf(out, "======================================================================================================="
               "========\n");
}

static void printStatement(const BankState *bank) {
  printHeader("PRINT ACCOUNT STATEMENT", bank->accountCount);
  if (bank->accountCount == 0) {
    printf("No active accounts found. Please create an account first.\n");
    pauseScreen();
    return;
  }

  int idx = -1;
  if (!verifyAccountAndPin(bank, "Enter Account Number (0 to cancel): ", &idx)) {
    pauseScreen();
    return;
  }

  const Account *acct = &bank->accounts[idx];
  printf("\n");
  renderStatementToStream(stdout, bank, acct);

  int exportChoice = 0;
  if (askYesNo("\nExport statement to text file? (y/n): ", &exportChoice) && exportChoice) {
    char filename[64];
    snprintf(filename, sizeof(filename), "statement_%d.txt", acct->accountNumber);
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
      printf("[ERROR] Could not create '%s'.\n", filename);
    } else {
      renderStatementToStream(fp, bank, acct);
      fclose(fp);
      printf("[SUCCESS] Statement exported to '%s'.\n", filename);
    }
  }
  pauseScreen();
}

static void closeAccount(BankState *bank) {
  printHeader("CLOSE ACCOUNT", bank->accountCount);
  if (bank->accountCount == 0) {
    printf("No active accounts found.\n");
    pauseScreen();
    return;
  }

  int idx = -1;
  if (!verifyAccountAndPin(bank, "Enter Account Number to Close (0 to cancel): ", &idx)) {
    pauseScreen();
    return;
  }

  Account closed = bank->accounts[idx];
  printf("\n");
  printAccountSummary(&closed);

  if (closed.balanceCents > 0) {
    char balStr[48];
    formatMoney(closed.balanceCents, balStr, sizeof(balStr));
    printf("Note: Remaining balance of %s will be settled/disbursed upon closure.\n", balStr);
  }

  int confirmed = 0;
  if (!askYesNo("Are you sure you want to permanently close this account? (y/n): ", &confirmed) || !confirmed) {
    printf("\nAccount closure cancelled.\n");
    pauseScreen();
    return;
  }

  recordTransaction(bank, closed.accountNumber, "CLOSE", closed.balanceCents, 0, 0,
                    closed.balanceCents > 0 ? "Account closed & balance settled" : "Account closed");

  for (size_t i = (size_t)idx; i + 1 < bank->accountCount; i++) {
    bank->accounts[i] = bank->accounts[i + 1];
  }
  bank->accountCount--;
  saveAccounts(bank);

  printf("\n[SUCCESS] Account %d (%s) has been closed.\n", closed.accountNumber, closed.holderName);
  pauseScreen();
}

/* -------------------------------------------------------------------------- */
/* Main Menu & Entry Point                                                    */
/* -------------------------------------------------------------------------- */

static void runMenu(BankState *bank) {
  while (1) {
    printHeader("MAIN MENU", bank->accountCount);
    printf("  1. Create Account\n");
    printf("  2. Deposit Amount\n");
    printf("  3. Withdraw Amount\n");
    printf("  4. Transfer Amount\n");
    printf("  5. Check Balance\n");
    printf("  6. Print Statement\n");
    printf("  7. Close Account\n");
    printf("  8. Exit\n\n");
    printDivider();

    int choice = 0;
    if (!readIntInRange("Enter your choice (1-8): ", 1, 8, &choice)) {
      printf("\nInput stream closed. Exiting...\n");
      break;
    }

    switch (choice) {
    case 1:
      createAccount(bank);
      break;
    case 2:
      depositAmount(bank);
      break;
    case 3:
      withdrawAmount(bank);
      break;
    case 4:
      transferAmount(bank);
      break;
    case 5:
      checkBalance(bank);
      break;
    case 6:
      printStatement(bank);
      break;
    case 7:
      closeAccount(bank);
      break;
    case 8:
      printHeader("GOODBYE", bank->accountCount);
      printf("Thank you for using the Banking Management System.\nGoodbye!\n");
      return;
    }
  }
}

int main(void) {
#ifdef _WIN32
  SetConsoleTitleA("Banking Management System");
#endif

  BankState bank;
  initBankState(&bank);
  runMenu(&bank);
  freeBankState(&bank);
  return 0;
}
