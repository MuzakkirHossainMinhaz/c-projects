#define __USE_MINGW_ANSI_STDIO 1

#include <ctype.h>
#include <stdint.h>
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
#define MAX_LOGIN_ATTEMPTS 3
#define MIN_PASSWORD_LEN 6
#define MAX_PASSWORD_LEN 32
#define SALT_HEX_LEN 16
#define SHA256_HEX_LEN 64

typedef struct {
  char firstName[32];
  char lastName[32];
  char username[32];
  char phone[20];
  char gender;
  char dob[16];
  char salt[SALT_HEX_LEN + 1];
  char passwordHash[SHA256_HEX_LEN + 1];
  char createdAt[24];
} UserAccount;

typedef struct {
  UserAccount *users;
  size_t count;
  size_t capacity;
  int loggedInIndex; /* -1 when no user is logged in */
} AuthStore;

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

static void printHeader(const char *subtitle, const AuthStore *store) {
  clearScreen();
  printf("=================================================================================================\n");
  printf("                                     AUTHENTICATION SYSTEM                                       \n");
  if (subtitle != NULL && subtitle[0] != '\0') {
    int len = (int)strlen(subtitle);
    int pad = (97 - len) / 2;
    if (pad < 0) {
      pad = 0;
    }
    printf("%*s%s\n", pad, "", subtitle);
  }
  if (store != NULL) {
    const char *sessionName = (store->loggedInIndex >= 0 && (size_t)store->loggedInIndex < store->count)
                                  ? store->users[store->loggedInIndex].username
                                  : "Guest (Not Logged In)";
    printf("   Registered Users: %-5lu                                  Session: %-28s\n", (unsigned long)store->count,
           sessionName);
  }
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
    /* Shift trimmed content to the beginning of the buffer */
    memmove(str, start, strlen(start) + 1);
  }
}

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

static int containsPipe(const char *str) { return str != NULL && strchr(str, '|') != NULL; }

static void getCurrentTimestamp(char *buf, size_t size) {
  time_t now = time(NULL);
  struct tm *tmInfo = localtime(&now);
  if (tmInfo != NULL) {
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", tmInfo);
  } else {
    snprintf(buf, size, "1970-01-01 00:00:00");
  }
}

/* -------------------------------------------------------------------------- */
/* SHA-256 Password Hashing & Salting                                         */
/* -------------------------------------------------------------------------- */

static uint32_t rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32U - n)); }

static void sha256Hex(const uint8_t *data, size_t len, char outHex[SHA256_HEX_LEN + 1]) {
  static const uint32_t k[64] = {
      0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
      0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
      0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU, 0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
      0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U, 0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
      0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
      0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U, 0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
      0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
      0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U, 0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U};

  uint32_t state[8] = {0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
                       0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U};

  /* Compute total padded length: message + 0x80 + zero padding + 8-byte bit length */
  size_t rem = (len + 1U) % 64U;
  size_t padZeros = (rem <= 56U) ? (56U - rem) : (64U + 56U - rem);
  size_t totalLen = len + 1U + padZeros + 8U;

  uint8_t *msg = (uint8_t *)calloc(totalLen, 1);
  if (msg == NULL) {
    outHex[0] = '\0';
    return;
  }

  if (len > 0) {
    memcpy(msg, data, len);
  }
  msg[len] = 0x80U;

  uint64_t bitLen = (uint64_t)len * 8ULL;
  for (int i = 0; i < 8; i++) {
    msg[totalLen - 1U - (size_t)i] = (uint8_t)((bitLen >> (i * 8)) & 0xFFU);
  }

  for (size_t offset = 0; offset < totalLen; offset += 64U) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
      size_t j = offset + (size_t)i * 4U;
      w[i] = ((uint32_t)msg[j] << 24) | ((uint32_t)msg[j + 1U] << 16) | ((uint32_t)msg[j + 2U] << 8) |
             (uint32_t)msg[j + 3U];
    }
    for (int i = 16; i < 64; i++) {
      uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
      uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];

    for (int i = 0; i < 64; i++) {
      uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
      uint32_t ch = (e & f) ^ ((~e) & g);
      uint32_t temp1 = h + S1 + ch + k[i] + w[i];
      uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
      uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t temp2 = S0 + maj;

      h = g;
      g = f;
      f = e;
      e = d + temp1;
      d = c;
      c = b;
      b = a;
      a = temp1 + temp2;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
  }

  free(msg);

  static const char hexDigits[] = "0123456789abcdef";
  for (int i = 0; i < 8; i++) {
    for (int j = 7; j >= 0; j--) {
      outHex[i * 8 + (7 - j)] = hexDigits[(state[i] >> (j * 4)) & 0xFU];
    }
  }
  outHex[SHA256_HEX_LEN] = '\0';
}

static void generateSalt(char outSalt[SALT_HEX_LEN + 1]) {
  static const char hexDigits[] = "0123456789abcdef";
  for (int i = 0; i < SALT_HEX_LEN; i++) {
    outSalt[i] = hexDigits[rand() % 16];
  }
  outSalt[SALT_HEX_LEN] = '\0';
}

static void hashPasswordWithSalt(const char *salt, const char *password, char outHash[SHA256_HEX_LEN + 1]) {
  char combined[128];
  snprintf(combined, sizeof(combined), "%s:%s", salt, password);
  sha256Hex((const uint8_t *)combined, strlen(combined), outHash);
}

static int verifyPassword(const UserAccount *user, const char *candidatePassword) {
  char computed[SHA256_HEX_LEN + 1];
  hashPasswordWithSalt(user->salt, candidatePassword, computed);
  return strcmp(user->passwordHash, computed) == 0;
}

/* -------------------------------------------------------------------------- */
/* Safe Input & Field Validation Helpers                                      */
/* -------------------------------------------------------------------------- */

static void discardLineRemainder(void) {
  int c;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}

/* Reads a full line from stdin, discarding overflow characters. Returns 0 on EOF. */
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

static int readSanitizedText(const char *prompt, char *buf, size_t size) {
  while (1) {
    if (!readLinePrompt(prompt, buf, size)) {
      return 0;
    }
    if (buf[0] == '\0') {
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

static int isValidUsername(const char *username) {
  size_t len = strlen(username);
  if (len < 3 || len > 24) {
    return 0;
  }
  for (size_t i = 0; i < len; i++) {
    unsigned char ch = (unsigned char)username[i];
    if (!isalnum(ch) && ch != '_' && ch != '.' && ch != '-') {
      return 0;
    }
  }
  return 1;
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

static int isValidDob(const char *dob) {
  /* Accept DD/MM/YYYY or YYYY-MM-DD */
  size_t len = strlen(dob);
  if (len != 10) {
    return 0;
  }
  if (dob[2] == '/' && dob[5] == '/') {
    for (int i = 0; i < 10; i++) {
      if (i != 2 && i != 5 && !isdigit((unsigned char)dob[i])) {
        return 0;
      }
    }
    return 1;
  }
  if (dob[4] == '-' && dob[7] == '-') {
    for (int i = 0; i < 10; i++) {
      if (i != 4 && i != 7 && !isdigit((unsigned char)dob[i])) {
        return 0;
      }
    }
    return 1;
  }
  return 0;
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
    if (equalsIgnoreCase(buf, "y") || equalsIgnoreCase(buf, "yes")) {
      *outYes = 1;
      return 1;
    }
    if (equalsIgnoreCase(buf, "n") || equalsIgnoreCase(buf, "no")) {
      *outYes = 0;
      return 1;
    }
    printf("Please enter 'y' for yes or 'n' for no.\n");
  }
}

/*
 * Reads a password with '*' masking on interactive Windows consoles (supporting
 * Backspace and ignoring Space/Tab as in the original programs), and falls back
 * to standard line input when stdin is piped.
 */
static int readMaskedPassword(const char *prompt, char *passOut, size_t size) {
  printf("%s", prompt);
  fflush(stdout);

#ifdef _WIN32
  if (IS_ATTY_FD(FD_STDIN)) {
    size_t idx = 0;
    while (1) {
      int ch = _getch();
      if (ch == '\r' || ch == '\n') {
        passOut[idx] = '\0';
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
        /* Consume two-byte Windows function/arrow scan code cleanly */
        (void)_getch();
      } else if (ch == '\t' || ch == ' ') {
        /* Ignore whitespace characters in passwords */
        continue;
      } else if (idx + 1 < size && isprint((unsigned char)ch)) {
        passOut[idx++] = (char)ch;
        printf("*");
        fflush(stdout);
      }
    }
  }
#endif
  return readLinePrompt(NULL, passOut, size);
}

static int readValidatedNewPassword(const char *prompt, char *passOut, size_t size) {
  while (1) {
    char buf[MAX_PASSWORD_LEN + 16];
    if (!readMaskedPassword(prompt, buf, sizeof(buf))) {
      return 0;
    }
    size_t len = strlen(buf);
    if (len < MIN_PASSWORD_LEN || len > MAX_PASSWORD_LEN) {
      printf("Password must be between %d and %d characters.\n", MIN_PASSWORD_LEN, MAX_PASSWORD_LEN);
      continue;
    }
    int hasSpace = 0;
    for (size_t i = 0; i < len; i++) {
      if (isspace((unsigned char)buf[i])) {
        hasSpace = 1;
        break;
      }
    }
    if (hasSpace || containsPipe(buf)) {
      printf("Password cannot contain spaces or '|'. Please try again.\n");
      continue;
    }
    snprintf(passOut, size, "%s", buf);
    return 1;
  }
}

static int readConfirmedNewPassword(char *passOut, size_t size) {
  while (1) {
    char confirm[MAX_PASSWORD_LEN + 16];
    if (!readValidatedNewPassword("New Password (6-32 chars): ", passOut, size)) {
      return 0;
    }
    if (!readMaskedPassword("Confirm Password         : ", confirm, sizeof(confirm))) {
      return 0;
    }
    if (strcmp(passOut, confirm) != 0) {
      printf("Passwords do not match. Please try again.\n");
      continue;
    }
    return 1;
  }
}

/* -------------------------------------------------------------------------- */
/* Store Management & Persistence                                             */
/* -------------------------------------------------------------------------- */

static int addUserToStore(AuthStore *store, const UserAccount *user) {
  if (store->count == store->capacity) {
    size_t newCap = store->capacity == 0 ? 16 : store->capacity * 2;
    UserAccount *resized = (UserAccount *)realloc(store->users, newCap * sizeof(UserAccount));
    if (resized == NULL) {
      return 0;
    }
    store->users = resized;
    store->capacity = newCap;
  }
  store->users[store->count++] = *user;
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

static int saveAccounts(const AuthStore *store) {
  char tempFile[64];
  snprintf(tempFile, sizeof(tempFile), "%s.tmp", ACCOUNTS_FILE);
  FILE *fp = fopen(tempFile, "w");
  if (fp == NULL) {
    printf("[ERROR] Could not open '%s' for writing.\n", ACCOUNTS_FILE);
    return 0;
  }

  for (size_t i = 0; i < store->count; i++) {
    const UserAccount *u = &store->users[i];
    fprintf(fp, "%s|%s|%s|%s|%c|%s|%s|%s|%s\n", u->username, u->firstName, u->lastName, u->phone, u->gender, u->dob,
            u->salt, u->passwordHash, u->createdAt);
  }

  if (fclose(fp) != 0) {
    printf("[ERROR] Failed to flush '%s'.\n", ACCOUNTS_FILE);
    return 0;
  }

  /* Replace the existing database file atomically after successful write */
  remove(ACCOUNTS_FILE);
  if (rename(tempFile, ACCOUNTS_FILE) != 0) {
    printf("[ERROR] Could not update '%s'.\n", ACCOUNTS_FILE);
    return 0;
  }
  return 1;
}

static void loadAccounts(AuthStore *store) {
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

    char *fields[10];
    if (splitPipeLine(line, fields, 10) != 9) {
      continue;
    }

    UserAccount u;
    memset(&u, 0, sizeof(u));
    snprintf(u.username, sizeof(u.username), "%s", fields[0]);
    snprintf(u.firstName, sizeof(u.firstName), "%s", fields[1]);
    snprintf(u.lastName, sizeof(u.lastName), "%s", fields[2]);
    snprintf(u.phone, sizeof(u.phone), "%s", fields[3]);
    u.gender = fields[4][0] != '\0' ? fields[4][0] : 'O';
    snprintf(u.dob, sizeof(u.dob), "%s", fields[5]);
    snprintf(u.salt, sizeof(u.salt), "%s", fields[6]);
    snprintf(u.passwordHash, sizeof(u.passwordHash), "%s", fields[7]);
    snprintf(u.createdAt, sizeof(u.createdAt), "%s", fields[8]);

    if (u.username[0] != '\0' && strlen(u.passwordHash) == SHA256_HEX_LEN) {
      addUserToStore(store, &u);
    }
  }

  fclose(fp);
}

static void initAuthStore(AuthStore *store) {
  memset(store, 0, sizeof(*store));
  store->loggedInIndex = -1;
  loadAccounts(store);
}

static void freeAuthStore(AuthStore *store) {
  free(store->users);
  memset(store, 0, sizeof(*store));
  store->loggedInIndex = -1;
}

static int findUserByUsername(const AuthStore *store, const char *username) {
  for (size_t i = 0; i < store->count; i++) {
    if (equalsIgnoreCase(store->users[i].username, username)) {
      return (int)i;
    }
  }
  return -1;
}

static void printUserProfile(const UserAccount *u) {
  const char *genderLabel = (u->gender == 'M') ? "Male" : (u->gender == 'F') ? "Female" : "Other";
  printDivider();
  printf("  Username     : %s\n", u->username);
  printf("  Full Name    : %s %s\n", u->firstName, u->lastName);
  printf("  Phone Number : %s\n", u->phone);
  printf("  Gender       : %s (%c)\n", genderLabel, u->gender);
  printf("  Date of Birth: %s\n", u->dob);
  printf("  Registered On: %s\n", u->createdAt);
  printDivider();
}

/* Prompts for username (or uses logged-in account) and verifies password up to MAX_LOGIN_ATTEMPTS times. */
static int authenticateTargetUser(const AuthStore *store, const char *prompt, int *outIndex) {
  int idx = store->loggedInIndex;

  if (idx < 0) {
    char username[32];
    if (!readSanitizedText(prompt, username, sizeof(username))) {
      return 0;
    }
    idx = findUserByUsername(store, username);
    if (idx < 0) {
      printf("\n[NOT FOUND] No account registered with username '%s'.\n", username);
      return 0;
    }
  } else {
    printf("Target Account: %s (%s %s)\n", store->users[idx].username, store->users[idx].firstName,
           store->users[idx].lastName);
  }

  for (int attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; attempt++) {
    char passBuf[MAX_PASSWORD_LEN + 16];
    if (!readMaskedPassword("Enter Current Password   : ", passBuf, sizeof(passBuf))) {
      return 0;
    }
    if (verifyPassword(&store->users[idx], passBuf)) {
      *outIndex = idx;
      return 1;
    }
    int remaining = MAX_LOGIN_ATTEMPTS - attempt;
    if (remaining > 0) {
      printf("[INVALID] Incorrect password. %d attempt(s) remaining.\n", remaining);
    }
  }

  printf("\n[LOCKED] Too many incorrect password attempts.\n");
  return 0;
}

/* Issues a random 6-digit verification challenge (adapted from Project-2-1.c). */
static int verifyRandomChallenge(void) {
  for (int attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; attempt++) {
    int code = 100000 + (rand() % 900000);
    printf("\nVerification Code: %d\n", code);
    int entered = 0;
    if (!readIntInRange("Enter the verification code shown above: ", 100000, 999999, &entered)) {
      return 0;
    }
    if (entered == code) {
      return 1;
    }
    int remaining = MAX_LOGIN_ATTEMPTS - attempt;
    if (remaining > 0) {
      printf("[MISMATCH] Code did not match. %d attempt(s) remaining.\n", remaining);
    }
  }
  printf("\n[FAILED] Verification challenge failed.\n");
  return 0;
}

/* -------------------------------------------------------------------------- */
/* Core Authentication Features                                               */
/* -------------------------------------------------------------------------- */

static void signupUser(AuthStore *store) {
  printHeader("SIGN UP - CREATE ACCOUNT", store);

  UserAccount u;
  memset(&u, 0, sizeof(u));

  if (!readSanitizedText("First Name               : ", u.firstName, sizeof(u.firstName))) {
    return;
  }
  if (!readSanitizedText("Last Name                : ", u.lastName, sizeof(u.lastName))) {
    return;
  }

  while (1) {
    if (!readSanitizedText("Username (3-24 chars)    : ", u.username, sizeof(u.username))) {
      return;
    }
    if (!isValidUsername(u.username)) {
      printf("Use 3-24 alphanumeric characters, '_', '.', or '-'.\n");
      continue;
    }
    if (findUserByUsername(store, u.username) >= 0) {
      printf("Username '%s' is already taken. Please choose another.\n", u.username);
      continue;
    }
    break;
  }

  while (1) {
    if (!readSanitizedText("Phone Number             : ", u.phone, sizeof(u.phone))) {
      return;
    }
    if (!isValidPhone(u.phone)) {
      printf("Invalid phone number. Enter 7-15 digits (optional +, -, spaces, parentheses).\n");
      continue;
    }
    break;
  }

  while (1) {
    char genderBuf[16];
    if (!readSanitizedText("Gender (M/F/O)           : ", genderBuf, sizeof(genderBuf))) {
      return;
    }
    char g = (char)toupper((unsigned char)genderBuf[0]);
    if (genderBuf[1] == '\0' && (g == 'M' || g == 'F' || g == 'O')) {
      u.gender = g;
      break;
    }
    printf("Please enter M (Male), F (Female), or O (Other).\n");
  }

  while (1) {
    if (!readSanitizedText("DOB (DD/MM/YYYY)         : ", u.dob, sizeof(u.dob))) {
      return;
    }
    if (!isValidDob(u.dob)) {
      printf("Invalid date format. Please use DD/MM/YYYY or YYYY-MM-DD.\n");
      continue;
    }
    break;
  }

  char rawPassword[MAX_PASSWORD_LEN + 16];
  if (!readConfirmedNewPassword(rawPassword, sizeof(rawPassword))) {
    return;
  }

  generateSalt(u.salt);
  hashPasswordWithSalt(u.salt, rawPassword, u.passwordHash);
  getCurrentTimestamp(u.createdAt, sizeof(u.createdAt));

  if (!addUserToStore(store, &u) || !saveAccounts(store)) {
    printf("\n[ERROR] Failed to save new account.\n");
    pauseScreen();
    return;
  }

  printf("\n[SUCCESS] Account created successfully!\n");
  printUserProfile(&u);
  pauseScreen();
}

static void loginUser(AuthStore *store) {
  printHeader("USER LOGIN", store);
  if (store->count == 0) {
    printf("No registered accounts found. Please sign up first.\n");
    pauseScreen();
    return;
  }

  if (store->loggedInIndex >= 0) {
    const UserAccount *current = &store->users[store->loggedInIndex];
    printf("You are currently logged in as '%s'.\n\n", current->username);
    printUserProfile(current);

    int doLogout = 0;
    if (askYesNo("\nWould you like to log out of this session? (y/n): ", &doLogout) && doLogout) {
      store->loggedInIndex = -1;
      printf("\n[SUCCESS] You have been logged out.\n");
    }
    pauseScreen();
    return;
  }

  char username[32];
  if (!readSanitizedText("Enter Username           : ", username, sizeof(username))) {
    return;
  }

  int idx = findUserByUsername(store, username);
  if (idx < 0) {
    printf("\n[ACCESS DENIED] Username '%s' not found.\n", username);
    pauseScreen();
    return;
  }

  const UserAccount *u = &store->users[idx];
  for (int attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; attempt++) {
    char passBuf[MAX_PASSWORD_LEN + 16];
    if (!readMaskedPassword("Enter Password           : ", passBuf, sizeof(passBuf))) {
      return;
    }
    if (verifyPassword(u, passBuf)) {
      store->loggedInIndex = idx;
      printHeader("WELCOME", store);
      printf("************ WELCOME, %s %s ************\n\n", u->firstName, u->lastName);
      printUserProfile(u);
      pauseScreen();
      return;
    }
    int remaining = MAX_LOGIN_ATTEMPTS - attempt;
    if (remaining > 0) {
      printf("[INCORRECT] Wrong password. %d attempt(s) remaining.\n", remaining);
    }
  }

  printf("\n[LOCKED] Too many failed login attempts.\n");
  pauseScreen();
}

static void recoverUsername(const AuthStore *store) {
  char phone[20], dob[16];
  if (!readSanitizedText("Registered Phone Number  : ", phone, sizeof(phone))) {
    return;
  }
  if (!readSanitizedText("Date of Birth (DD/MM/YYYY): ", dob, sizeof(dob))) {
    return;
  }

  int matches = 0;
  printf("\n");
  for (size_t i = 0; i < store->count; i++) {
    const UserAccount *u = &store->users[i];
    if (strcmp(u->phone, phone) == 0 && strcmp(u->dob, dob) == 0) {
      if (matches == 0) {
        printf("[FOUND] Matching account(s):\n");
      }
      printUserProfile(u);
      matches++;
    }
  }
  if (matches == 0) {
    printf("[NOT FOUND] No account matched that phone number and date of birth.\n");
  }
  pauseScreen();
}

static void resetForgottenPassword(AuthStore *store) {
  char username[32], phone[20], dob[16];
  if (!readSanitizedText("Enter Username           : ", username, sizeof(username))) {
    return;
  }
  int idx = findUserByUsername(store, username);
  if (idx < 0) {
    printf("\n[NOT FOUND] No account found for username '%s'.\n", username);
    pauseScreen();
    return;
  }

  if (!readSanitizedText("Registered Phone Number  : ", phone, sizeof(phone))) {
    return;
  }
  if (!readSanitizedText("Date of Birth (DD/MM/YYYY): ", dob, sizeof(dob))) {
    return;
  }

  UserAccount *u = &store->users[idx];
  if (strcmp(u->phone, phone) != 0 || strcmp(u->dob, dob) != 0) {
    printf("\n[DENIED] Identity verification details do not match our records.\n");
    pauseScreen();
    return;
  }

  if (!verifyRandomChallenge()) {
    pauseScreen();
    return;
  }

  char newPass[MAX_PASSWORD_LEN + 16];
  if (!readConfirmedNewPassword(newPass, sizeof(newPass))) {
    return;
  }

  generateSalt(u->salt);
  hashPasswordWithSalt(u->salt, newPass, u->passwordHash);
  if (saveAccounts(store)) {
    printf("\n[SUCCESS] Password reset successfully for '%s'.\n", u->username);
  }
  pauseScreen();
}

static void forgotCredentials(AuthStore *store) {
  printHeader("FORGOT USERNAME OR PASSWORD", store);
  if (store->count == 0) {
    printf("No registered accounts found.\n");
    pauseScreen();
    return;
  }

  printf("  1. Recover Username (by Phone & DOB)\n");
  printf("  2. Reset Forgotten Password\n");
  printf("  3. Return to Main Menu\n\n");
  printDivider();

  int choice = 0;
  if (!readIntInRange("Enter your choice (1-3): ", 1, 3, &choice)) {
    return;
  }

  if (choice == 1) {
    recoverUsername(store);
  } else if (choice == 2) {
    resetForgottenPassword(store);
  }
}

static void changePassword(AuthStore *store) {
  printHeader("CHANGE PASSWORD", store);
  if (store->count == 0) {
    printf("No registered accounts found.\n");
    pauseScreen();
    return;
  }

  int idx = -1;
  if (!authenticateTargetUser(store, "Enter Username           : ", &idx)) {
    pauseScreen();
    return;
  }

  if (!verifyRandomChallenge()) {
    pauseScreen();
    return;
  }

  char newPass[MAX_PASSWORD_LEN + 16];
  printf("\n");
  if (!readConfirmedNewPassword(newPass, sizeof(newPass))) {
    return;
  }

  UserAccount *u = &store->users[idx];
  generateSalt(u->salt);
  hashPasswordWithSalt(u->salt, newPass, u->passwordHash);
  if (saveAccounts(store)) {
    printf("\n[SUCCESS] Password changed successfully for '%s'.\n", u->username);
  }
  pauseScreen();
}

static void deleteAccount(AuthStore *store) {
  printHeader("DELETE ACCOUNT", store);
  if (store->count == 0) {
    printf("No registered accounts found.\n");
    pauseScreen();
    return;
  }

  int idx = -1;
  if (!authenticateTargetUser(store, "Enter Username to Delete : ", &idx)) {
    pauseScreen();
    return;
  }

  UserAccount removed = store->users[idx];
  printf("\n");
  printUserProfile(&removed);

  int confirmed = 0;
  if (!askYesNo("Are you sure you want to permanently delete this account? (y/n): ", &confirmed) || !confirmed) {
    printf("\nAccount deletion cancelled.\n");
    pauseScreen();
    return;
  }

  for (size_t i = (size_t)idx; i + 1 < store->count; i++) {
    store->users[i] = store->users[i + 1];
  }
  store->count--;

  /* Keep loggedInIndex consistent after array compaction */
  if (store->loggedInIndex == idx) {
    store->loggedInIndex = -1;
  } else if (store->loggedInIndex > idx) {
    store->loggedInIndex--;
  }

  if (saveAccounts(store)) {
    printf("\n[SUCCESS] Account '%s' deleted permanently.\n", removed.username);
  }
  pauseScreen();
}

/* -------------------------------------------------------------------------- */
/* Main Menu & Entry Point                                                    */
/* -------------------------------------------------------------------------- */

static void runMenu(AuthStore *store) {
  while (1) {
    printHeader("MAIN MENU", store);
    printf("  1. Sign Up\n");
    printf("  2. %s\n", store->loggedInIndex >= 0 ? "View Profile / Logout" : "Login");
    printf("  3. Recover Account\n");
    printf("  4. Change Password\n");
    printf("  5. Delete Account\n");
    printf("  6. Exit\n\n");
    printDivider();

    int choice = 0;
    if (!readIntInRange("Enter your choice (1-6): ", 1, 6, &choice)) {
      printf("\nInput stream closed. Exiting...\n");
      break;
    }

    switch (choice) {
    case 1:
      signupUser(store);
      break;
    case 2:
      loginUser(store);
      break;
    case 3:
      forgotCredentials(store);
      break;
    case 4:
      changePassword(store);
      break;
    case 5:
      deleteAccount(store);
      break;
    case 6:
      printHeader("GOODBYE", store);
      printf("Thank you for using the Authentication System.\nGoodbye!\n");
      return;
    }
  }
}

int main(void) {
#ifdef _WIN32
  SetConsoleTitleA("Authentication System");
#endif

  /* Mix wall-clock time and stack address entropy for PRNG seeding */
  srand((unsigned int)time(NULL) ^ (unsigned int)(uintptr_t)&main);

  AuthStore store;
  initAuthStore(&store);
  runMenu(&store);
  freeAuthStore(&store);
  return 0;
}
