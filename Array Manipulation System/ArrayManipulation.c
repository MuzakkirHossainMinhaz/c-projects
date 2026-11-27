#define __USE_MINGW_ANSI_STDIO 1
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#define MAX_CAPACITY 100
#define DEFAULT_SAVE_FILE "array_data.txt"

/* Global Array State */
int arr[MAX_CAPACITY];
int size = 0;

/* Helper UI functions */
void clearScreen();
void pauseScreen();
void printHeader(const char *subtitle);
void printDivider();
int readInt(const char *prompt);
int readIntBounded(const char *prompt, int minVal, int maxVal);
void readLine(char *buffer, int maxLen, const char *prompt);
int isArraySortedAscending();
int isArraySortedDescending();
int isPrime(int n);
void swapElements(int *a, int *b);
void reverseSubarray(int *a, int start, int end);

/* Display */
void displayArray();

/* 1. Basic Operations */
void basicOperationsMenu();
void addElement();
void insertElement();
void editElement();
void deleteElement();
void clearArray();

/* 2. Search & Sort */
void searchSortMenu();
void searchElement();
void sortArray();

/* 3. Mathematical & Advanced Statistics */
void statisticsMenu();
void findMaxMin();
void findSumAvg();
void findMedian();
void findMode();
void findSecondMaxMin();
void showFrequencyTable();
void findPrimes();
void showSummary();

/* 4. Array Transformations */
void transformationsMenu();
void reverseArray();
void rotateArrayLeft();
void rotateArrayRight();
void shuffleArray();

/* 5. Data Cleaning & Filtering */
void cleaningFilteringMenu();
void removeDuplicates();
void filterArray();

/* 6. Bulk Generation & Convenience */
void bulkOperationsMenu();
void fillRandom();
void batchAdd();

/* 7. File Persistence */
void filePersistenceMenu();
void saveToFile();
void loadFromFile();

int main() {
  SetConsoleTitleA("Array Manipulation System");
  srand((unsigned int)time(NULL));

  /* Pre-populate with initial sample values for immediate testing */
  arr[0] = 45;
  arr[1] = 12;
  arr[2] = 89;
  arr[3] = 34;
  arr[4] = 67;
  size = 5;

  int choice;
  while (1) {
    printHeader("MAIN DASHBOARD");

    printf("  CURRENT STATE: Size = %d / %d elements | Status: %s\n\n", size,
           MAX_CAPACITY,
           (size == 0)              ? "Empty"
           : (size == MAX_CAPACITY) ? "Full"
                                    : "Active");

    printf("  "
           "+------------------------------------------------------------------"
           "--------------------+\n");
    printf("  |                                   MODULE NAVIGATION            "
           "                      |\n");
    printf("  "
           "+------------------------------------------------------------------"
           "--------------------+\n");
    printf("  |  [ 1] Basic Operations       (Add, Insert, Edit, Delete, "
           "Clear)                      |\n");
    printf("  |  [ 2] Visual Array Display   (Formatted Cell Grid & Index Map) "
           "                      |\n");
    printf("  |  [ 3] Search & Sort          (Linear & Binary Search, "
           "Ascending/Descending Sort)     |\n");
    printf("  |  [ 4] Math & Statistics      (Max/Min, Mean, Median, Mode, 2nd "
           "Max/Min, Primes)      |\n");
    printf("  |  [ 5] Transformations        (Reverse, Rotate Left/Right, "
           "Shuffle)                   |\n");
    printf("  |  [ 6] Cleaning & Filtering   (Remove Duplicates, Filter "
           "Even/Odd/Threshold)          |\n");
    printf("  |  [ 7] Bulk Operations        (Fill Random Numbers, "
           "Space-Separated Batch Add)        |\n");
    printf("  |  [ 8] File Persistence       (Save Array to File, Load from "
           "File)                    |\n");
    printf("  |  [ 9] Exit Program                                             "
           "                      |\n");
    printf("  "
           "+------------------------------------------------------------------"
           "--------------------+\n\n");

    choice = readIntBounded("  Select Module (1-9): ", 1, 9);

    switch (choice) {
    case 1:
      basicOperationsMenu();
      break;
    case 2:
      displayArray();
      pauseScreen();
      break;
    case 3:
      searchSortMenu();
      break;
    case 4:
      statisticsMenu();
      break;
    case 5:
      transformationsMenu();
      break;
    case 6:
      cleaningFilteringMenu();
      break;
    case 7:
      bulkOperationsMenu();
      break;
    case 8:
      filePersistenceMenu();
      break;
    case 9:
      printHeader("GOODBYE");
      printf("  Thank you for using the Array Manipulation System!\n");
      printf("  Have a productive day.\n\n");
      Sleep(700);
      exit(0);
      break;
    default:
      break;
    }
  }

  return 0;
}

/* UI & Utility Functions */
void clearScreen() { system("cls"); }

void pauseScreen() {
  printf("\n  Press [Enter] to continue...");
  fflush(stdout);
  int c;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}

void printHeader(const char *subtitle) {
  clearScreen();
  printf("====================================================================="
         "=====================\n");
  printf("                                ARRAY MANIPULATION SYSTEM            "
         "                     \n");
  if (subtitle && strlen(subtitle) > 0) {
    int len = (int)strlen(subtitle);
    int pad = (90 - len) / 2;
    if (pad < 0)
      pad = 0;
    printf("%*s%s\n", pad, "", subtitle);
  }
  printf("====================================================================="
         "=====================\n\n");
}

void printDivider() {
  printf("---------------------------------------------------------------------"
         "---------------------\n");
}

int readInt(const char *prompt) {
  char buf[64];
  while (1) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, sizeof(buf), stdin) == NULL)
      return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    char *p = buf;
    while (*p && isspace((unsigned char)*p))
      p++;
    if (*p == '\0')
      continue;

    char *endptr;
    long val = strtol(p, &endptr, 10);
    while (*endptr && isspace((unsigned char)*endptr))
      endptr++;
    if (*endptr == '\0') {
      return (int)val;
    }
    printf("  [!] Invalid input. Please enter a valid integer.\n");
  }
}

int readIntBounded(const char *prompt, int minVal, int maxVal) {
  while (1) {
    int val = readInt(prompt);
    if (val >= minVal && val <= maxVal) {
      return val;
    }
    printf("  [!] Out of bounds! Please enter a value between %d and %d.\n",
           minVal, maxVal);
  }
}

void readLine(char *buffer, int maxLen, const char *prompt) {
  printf("%s", prompt);
  fflush(stdout);
  if (fgets(buffer, maxLen, stdin) != NULL) {
    buffer[strcspn(buffer, "\r\n")] = '\0';
  } else {
    buffer[0] = '\0';
  }
}

int isArraySortedAscending() {
  if (size <= 1)
    return 1;
  for (int i = 0; i < size - 1; i++) {
    if (arr[i] > arr[i + 1])
      return 0;
  }
  return 1;
}

int isArraySortedDescending() {
  if (size <= 1)
    return 1;
  for (int i = 0; i < size - 1; i++) {
    if (arr[i] < arr[i + 1])
      return 0;
  }
  return 1;
}

int isPrime(int n) {
  if (n <= 1)
    return 0;
  if (n <= 3)
    return 1;
  if (n % 2 == 0 || n % 3 == 0)
    return 0;
  for (int i = 5; i * i <= n; i += 6) {
    if (n % i == 0 || n % (i + 2) == 0)
      return 0;
  }
  return 1;
}

void swapElements(int *a, int *b) {
  int temp = *a;
  *a = *b;
  *b = temp;
}

void reverseSubarray(int *a, int start, int end) {
  while (start < end) {
    swapElements(&a[start], &a[end]);
    start++;
    end--;
  }
}

/* Display Function */
void displayArray() {
  printf("\n  VISUAL ARRAY REPRESENTATION:\n");

  if (size == 0) {
    printf("  [ ] (Array is currently empty)\n\n");
    return;
  }

  const int perRow = 10;
  for (int start = 0; start < size; start += perRow) {
    int count = (size - start < perRow) ? (size - start) : perRow;

    /* Indices */
    printf("  Index: ");
    for (int i = 0; i < count; i++) {
      printf("  [%2d] ", start + i);
    }
    printf("\n");

    /* Top Border */
    printf("         ");
    for (int i = 0; i < count; i++) {
      printf("+------");
    }
    printf("+\n");

    /* Values */
    printf("  Value: ");
    for (int i = 0; i < count; i++) {
      printf("| %4d ", arr[start + i]);
    }
    printf("|\n");

    /* Bottom Border */
    printf("         ");
    for (int i = 0; i < count; i++) {
      printf("+------");
    }
    printf("+\n\n");
  }

  printf("  Size: %d | Capacity: %d | Free Slots: %d\n", size, MAX_CAPACITY,
         MAX_CAPACITY - size);
}

/* ========================================================================= */
/* MODULE 1: BASIC OPERATIONS                                                */
/* ========================================================================= */
void basicOperationsMenu() {
  while (1) {
    printHeader("MODULE: BASIC OPERATIONS");
    displayArray();
    printDivider();
    printf("  [1] Add Element (Append to End)\n");
    printf("  [2] Insert Element (at Specific Index)\n");
    printf("  [3] Edit Element (Update by Index)\n");
    printf("  [4] Delete Element (by Index or Value)\n");
    printf("  [5] Clear Array (Reset to 0)\n");
    printf("  [6] Return to Main Menu\n");
    printDivider();

    int choice = readIntBounded("  Select operation (1-6): ", 1, 6);
    switch (choice) {
    case 1:
      addElement();
      break;
    case 2:
      insertElement();
      break;
    case 3:
      editElement();
      break;
    case 4:
      deleteElement();
      break;
    case 5:
      clearArray();
      break;
    case 6:
      return;
    }
  }
}

void addElement() {
  printHeader("ADD ELEMENT (APPEND)");

  if (size >= MAX_CAPACITY) {
    printf(
        "  [ERROR] Array is full! Maximum capacity of %d elements reached.\n",
        MAX_CAPACITY);
    pauseScreen();
    return;
  }

  int val = readInt("  Enter integer value to append: ");
  arr[size] = val;
  size++;

  printf("\n  [SUCCESS] Value %d appended at index [%d].\n", val, size - 1);
  displayArray();
  pauseScreen();
}

void insertElement() {
  printHeader("INSERT ELEMENT");

  if (size >= MAX_CAPACITY) {
    printf("  [ERROR] Array is full! Cannot insert new element.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printf("  Valid insertion indices: 0 to %d\n", size);
  int index = readIntBounded("  Enter target insertion index: ", 0, size);
  int val = readInt("  Enter integer value to insert: ");

  for (int i = size; i > index; i--) {
    arr[i] = arr[i - 1];
  }
  arr[index] = val;
  size++;

  printf("\n  [SUCCESS] Inserted value %d at index [%d]. Elements shifted "
         "right.\n",
         val, index);
  displayArray();
  pauseScreen();
}

void editElement() {
  printHeader("EDIT / UPDATE ELEMENT");

  if (size == 0) {
    printf("  [EMPTY] Array is empty. Nothing to edit.\n");
    pauseScreen();
    return;
  }

  displayArray();
  int index = readIntBounded("  Enter index to edit (0 to max): ", 0, size - 1);
  printf("  Current value at index [%d]: %d\n", index, arr[index]);

  int newVal = readInt("  Enter new value: ");
  int oldVal = arr[index];
  arr[index] = newVal;

  printf("\n  [SUCCESS] Index [%d] updated: %d -> %d\n", index, oldVal, newVal);
  displayArray();
  pauseScreen();
}

void deleteElement() {
  printHeader("DELETE ELEMENT");

  if (size == 0) {
    printf("  [EMPTY] Array is already empty.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();
  printf("  [1] Delete by Index\n");
  printf("  [2] Delete by Value (First Occurrence)\n");
  printf("  [3] Delete by Value (All Occurrences)\n");
  printf("  [4] Cancel\n");
  printDivider();

  int choice = readIntBounded("  Choose deletion method (1-4): ", 1, 4);

  if (choice == 1) {
    int index = readIntBounded("  Enter index to delete: ", 0, size - 1);
    int deletedVal = arr[index];

    for (int i = index; i < size - 1; i++) {
      arr[i] = arr[i + 1];
    }
    size--;
    printf("\n  [SUCCESS] Deleted element %d at index [%d]. Elements shifted "
           "left.\n",
           deletedVal, index);
  } else if (choice == 2) {
    int target = readInt("  Enter value to delete: ");
    int found = -1;
    for (int i = 0; i < size; i++) {
      if (arr[i] == target) {
        found = i;
        break;
      }
    }
    if (found == -1) {
      printf("\n  [NOT FOUND] Value %d does not exist in the array.\n", target);
    } else {
      for (int i = found; i < size - 1; i++) {
        arr[i] = arr[i + 1];
      }
      size--;
      printf("\n  [SUCCESS] Removed first occurrence of %d at index [%d].\n",
             target, found);
    }
  } else if (choice == 3) {
    int target = readInt("  Enter value to delete all occurrences of: ");
    int writeIdx = 0;
    int removeCount = 0;

    for (int i = 0; i < size; i++) {
      if (arr[i] != target) {
        arr[writeIdx++] = arr[i];
      } else {
        removeCount++;
      }
    }
    size = writeIdx;

    if (removeCount == 0) {
      printf("\n  [NOT FOUND] Value %d does not exist in array.\n", target);
    } else {
      printf("\n  [SUCCESS] Removed %d occurrence(s) of value %d.\n",
             removeCount, target);
    }
  } else {
    printf("\n  [CANCELLED] Deletion cancelled.\n");
  }

  displayArray();
  pauseScreen();
}

void clearArray() {
  printHeader("CLEAR ARRAY");

  if (size == 0) {
    printf("  [NOTE] Array is already empty.\n");
    pauseScreen();
    return;
  }

  printf("  WARNING: This will remove all %d elements.\n", size);
  char buf[32];
  readLine(buf, sizeof(buf),
           "  Are you sure you want to clear the entire array? (y/N): ");
  if (buf[0] == 'y' || buf[0] == 'Y') {
    size = 0;
    printf("\n  [CLEARED] Array has been reset to size 0.\n");
  } else {
    printf("\n  [CANCELLED] Clear operation cancelled.\n");
  }
  pauseScreen();
}

/* ========================================================================= */
/* MODULE 2: SEARCH & SORT                                                   */
/* ========================================================================= */
void searchSortMenu() {
  while (1) {
    printHeader("MODULE: SEARCH & SORT");
    displayArray();
    printDivider();
    printf("  [1] Search Element (Linear or Binary Search)\n");
    printf("  [2] Sort Elements\n");
    printf("  [3] Return to Main Menu\n");
    printDivider();

    int choice = readIntBounded("  Select option (1-3): ", 1, 3);
    switch (choice) {
    case 1:
      searchElement();
      break;
    case 2:
      sortArray();
      break;
    case 3:
      return;
    }
  }
}

void searchElement() {
  printHeader("SEARCH ELEMENT");

  if (size == 0) {
    printf("  [EMPTY] Array is empty. Nothing to search.\n");
    pauseScreen();
    return;
  }

  displayArray();
  int target = readInt("  Enter integer value to search: ");
  printDivider();

  int isAsc = isArraySortedAscending();
  printf("  Search Methods:\n");
  printf("  [1] Linear Search (O(n) - Works on any array)\n");
  if (isAsc) {
    printf("  [2] Binary Search (O(log n) - Array is currently sorted "
           "ascending)\n");
  } else {
    printf("  [2] Binary Search (Will sort array ascending first)\n");
  }
  printDivider();

  int choice = readIntBounded("  Select search method (1-2): ", 1, 2);

  if (choice == 1) {
    int foundCount = 0;
    printf("\n  Linear Search Results for value %d:\n", target);
    for (int i = 0; i < size; i++) {
      if (arr[i] == target) {
        printf("  -> Found at index [%d]\n", i);
        foundCount++;
      }
    }
    if (foundCount == 0) {
      printf("  [NOT FOUND] Value %d does not exist in the array.\n", target);
    } else {
      printf("  Total matches found: %d\n", foundCount);
    }
  } else {
    if (!isAsc) {
      printf("\n  [AUTO-SORT] Sorting array ascending to enable Binary "
             "Search...\n");
      for (int i = 0; i < size - 1; i++) {
        for (int j = 0; j < size - i - 1; j++) {
          if (arr[j] > arr[j + 1])
            swapElements(&arr[j], &arr[j + 1]);
        }
      }
      displayArray();
    }

    int low = 0, high = size - 1, foundIdx = -1, steps = 0;
    while (low <= high) {
      steps++;
      int mid = low + (high - low) / 2;
      if (arr[mid] == target) {
        foundIdx = mid;
        break;
      }
      if (arr[mid] < target)
        low = mid + 1;
      else
        high = mid - 1;
    }

    if (foundIdx != -1) {
      printf("\n  [BINARY SEARCH MATCH] Found %d at index [%d] in %d "
             "comparison(s).\n",
             target, foundIdx, steps);
    } else {
      printf("\n  [BINARY SEARCH NOT FOUND] Value %d not found after %d "
             "comparison(s).\n",
             target, steps);
    }
  }

  pauseScreen();
}

void sortArray() {
  printHeader("SORT ARRAY");

  if (size <= 1) {
    printf("  [NOTE] Array has %d element(s). It is already sorted.\n", size);
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();
  printf("  [1] Sort Ascending  (Smallest to Largest)\n");
  printf("  [2] Sort Descending (Largest to Smallest)\n");
  printf("  [3] Cancel\n");
  printDivider();

  int choice = readIntBounded("  Select sort direction (1-3): ", 1, 3);

  if (choice == 1) {
    for (int i = 0; i < size - 1; i++) {
      for (int j = 0; j < size - i - 1; j++) {
        if (arr[j] > arr[j + 1])
          swapElements(&arr[j], &arr[j + 1]);
      }
    }
    printf("\n  [SUCCESS] Array sorted in Ascending order!\n");
    displayArray();
  } else if (choice == 2) {
    for (int i = 0; i < size - 1; i++) {
      for (int j = 0; j < size - i - 1; j++) {
        if (arr[j] < arr[j + 1])
          swapElements(&arr[j], &arr[j + 1]);
      }
    }
    printf("\n  [SUCCESS] Array sorted in Descending order!\n");
    displayArray();
  }

  pauseScreen();
}

/* ========================================================================= */
/* MODULE 3: MATHEMATICAL & ADVANCED STATISTICS                              */
/* ========================================================================= */
void statisticsMenu() {
  while (1) {
    printHeader("MODULE: MATHEMATICAL & ADVANCED STATISTICS");
    displayArray();
    printDivider();
    printf("  [1] Full Summary & Metrics Overview\n");
    printf("  [2] Find Maximum & Minimum (with Index Positions)\n");
    printf("  [3] Calculate Sum & Average\n");
    printf("  [4] Find Median & Mode\n");
    printf("  [5] Find Second Maximum & Second Minimum\n");
    printf("  [6] Unique Elements & Frequency Table\n");
    printf("  [7] Detect & Count Prime Numbers\n");
    printf("  [8] Return to Main Menu\n");
    printDivider();

    int choice = readIntBounded("  Select statistical tool (1-8): ", 1, 8);
    switch (choice) {
    case 1:
      showSummary();
      break;
    case 2:
      findMaxMin();
      break;
    case 3:
      findSumAvg();
      break;
    case 4:
      findMedian();
      findMode();
      pauseScreen();
      break;
    case 5:
      findSecondMaxMin();
      break;
    case 6:
      showFrequencyTable();
      break;
    case 7:
      findPrimes();
      break;
    case 8:
      return;
    }
  }
}

void showSummary() {
  printHeader("ARRAY SUMMARY & METRICS");

  if (size == 0) {
    printf("  [EMPTY] Array is empty. Add elements to view statistics.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();

  long long sum = 0;
  int minVal = arr[0], maxVal = arr[0];
  int evenCount = 0, oddCount = 0;
  int posCount = 0, negCount = 0, zeroCount = 0;

  for (int i = 0; i < size; i++) {
    sum += arr[i];
    if (arr[i] < minVal)
      minVal = arr[i];
    if (arr[i] > maxVal)
      maxVal = arr[i];
    if (arr[i] % 2 == 0)
      evenCount++;
    else
      oddCount++;
    if (arr[i] > 0)
      posCount++;
    else if (arr[i] < 0)
      negCount++;
    else
      zeroCount++;
  }

  double avg = (double)sum / size;

  printf("  STATISTICAL BREAKDOWN:\n");
  printf("  * Total Elements (n)    : %d\n", size);
  printf("  * Maximum Element       : %d\n", maxVal);
  printf("  * Minimum Element       : %d\n", minVal);
  printf("  * Dynamic Range         : %d\n", maxVal - minVal);
  printf("  * Total Sum (sigma)     : %lld\n", sum);
  printf("  * Average (Mean)        : %.2f\n", avg);
  printf("  * Even Numbers Count    : %d\n", evenCount);
  printf("  * Odd Numbers Count     : %d\n", oddCount);
  printf("  * Positive Numbers      : %d\n", posCount);
  printf("  * Negative Numbers      : %d\n", negCount);
  printf("  * Zeroes                : %d\n", zeroCount);
  printf("  * Sorted Status         : %s\n",
         isArraySortedAscending()    ? "Ascending"
         : isArraySortedDescending() ? "Descending"
                                     : "Unsorted");

  pauseScreen();
}

void findMaxMin() {
  printHeader("MAXIMUM & MINIMUM ELEMENTS");

  if (size == 0) {
    printf("  [EMPTY] Array is empty.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();

  int maxIdx = 0, minIdx = 0;
  int maxVal = arr[maxIdx], minVal = arr[minIdx];
  for (int i = 1; i < size; i++) {
    if (arr[i] > maxVal) {
      maxVal = arr[i];
      maxIdx = i;
    }
    if (arr[i] < minVal) {
      minVal = arr[i];
      minIdx = i;
    }
  }

  printf("  MAXIMUM: %d | Found at index: %d\n", maxVal, maxIdx);
  int maxCount = 0;
  for (int i = 0; i < size; i++) {
    if (arr[i] == maxVal) {
      printf("[%d] ", i);
      maxCount++;
    }
  }
  printf("(Count: %d)\n", maxCount);

  printf("  MINIMUM: %d | Found at index: %d\n", minVal, minIdx);
  int minCount = 0;
  for (int i = 0; i < size; i++) {
    if (arr[i] == minVal) {
      printf("[%d] ", i);
      minCount++;
    }
  }
  printf("(Count: %d)\n", minCount);

  pauseScreen();
}

void findSumAvg() {
  printHeader("SUM & AVERAGE");

  if (size == 0) {
    printf("  [EMPTY] Array is empty.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();

  long long sum = 0;
  for (int i = 0; i < size; i++)
    sum += arr[i];
  double avg = (double)sum / size;

  printf("  Array Size (n)   : %d\n", size);
  printf("  Total Sum        : %lld\n", sum);
  printf("  Average (Mean)   : %.4f\n", avg);

  pauseScreen();
}

void findMedian() {
  if (size == 0)
    return;

  /* Copy and sort temporary buffer so original array stays untouched */
  int temp[MAX_CAPACITY];
  memcpy(temp, arr, size * sizeof(int));
  for (int i = 0; i < size - 1; i++) {
    for (int j = 0; j < size - i - 1; j++) {
      if (temp[j] > temp[j + 1])
        swapElements(&temp[j], &temp[j + 1]);
    }
  }

  double median;
  int mid = size / 2;
  if (size % 2 != 0) {
    median = (double)temp[mid];
  } else {
    median = (temp[mid - 1] + temp[mid]) / 2.0;
  }

  printDivider();
  printf("  MEDIAN CALCULATION:\n");
  printf("  * Sorted View  : ");
  for (int i = 0; i < size; i++)
    printf("%d ", temp[i]);
  printf("\n  * Median Value : %.2f\n", median);
}

void findMode() {
  if (size == 0)
    return;

  int maxFreq = 0;
  for (int i = 0; i < size; i++) {
    int count = 0;
    for (int j = 0; j < size; j++) {
      if (arr[j] == arr[i])
        count++;
    }
    if (count > maxFreq)
      maxFreq = count;
  }

  printf("\n  MODE CALCULATION:\n");
  if (maxFreq <= 1) {
    printf(
        "  * Mode: All elements appear with frequency = 1 (No unique mode).\n");
  } else {
    printf("  * Maximum Frequency: %d times\n", maxFreq);
    printf("  * Mode Element(s)  : ");
    int printed[MAX_CAPACITY];
    int pCount = 0;
    for (int i = 0; i < size; i++) {
      int count = 0;
      for (int j = 0; j < size; j++) {
        if (arr[j] == arr[i])
          count++;
      }
      if (count == maxFreq) {
        int already = 0;
        for (int k = 0; k < pCount; k++) {
          if (printed[k] == arr[i]) {
            already = 1;
            break;
          }
        }
        if (!already) {
          printf("%d ", arr[i]);
          printed[pCount++] = arr[i];
        }
      }
    }
    printf("\n");
  }
}

void findSecondMaxMin() {
  printHeader("SECOND MAXIMUM & SECOND MINIMUM");

  if (size < 2) {
    printf("  [NOTE] Need at least 2 elements in the array.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();

  int maxVal = arr[0], minVal = arr[0];
  for (int i = 1; i < size; i++) {
    if (arr[i] > maxVal)
      maxVal = arr[i];
    if (arr[i] < minVal)
      minVal = arr[i];
  }

  int foundSecondMax = 0, secondMax = 0;
  int foundSecondMin = 0, secondMin = 0;

  for (int i = 0; i < size; i++) {
    if (arr[i] < maxVal) {
      if (!foundSecondMax || arr[i] > secondMax) {
        secondMax = arr[i];
        foundSecondMax = 1;
      }
    }
    if (arr[i] > minVal) {
      if (!foundSecondMin || arr[i] < secondMin) {
        secondMin = arr[i];
        foundSecondMin = 1;
      }
    }
  }

  printf("  * Largest Element        : %d\n", maxVal);
  if (foundSecondMax) {
    printf("  * Second Largest Element : %d\n", secondMax);
  } else {
    printf("  * Second Largest Element : None (all elements are equal)\n");
  }

  printf("\n  * Smallest Element       : %d\n", minVal);
  if (foundSecondMin) {
    printf("  * Second Smallest Element: %d\n", secondMin);
  } else {
    printf("  * Second Smallest Element: None (all elements are equal)\n");
  }

  pauseScreen();
}

void showFrequencyTable() {
  printHeader("FREQUENCY TABLE");

  if (size == 0) {
    printf("  [EMPTY] Array is empty.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();

  int visited[MAX_CAPACITY] = {0};
  printf("  +----------------------+----------------------+\n");
  printf("  | UNIQUE ELEMENT       | OCCURRENCE COUNT     |\n");
  printf("  +----------------------+----------------------+\n");

  int uniqueCount = 0;
  for (int i = 0; i < size; i++) {
    if (visited[i])
      continue;
    int count = 1;
    for (int j = i + 1; j < size; j++) {
      if (arr[i] == arr[j]) {
        visited[j] = 1;
        count++;
      }
    }
    printf("  | %-20d | %-20d |\n", arr[i], count);
    uniqueCount++;
  }
  printf("  +----------------------+----------------------+\n");
  printf("  Total Unique Values: %d / %d total elements\n", uniqueCount, size);

  pauseScreen();
}

void findPrimes() {
  printHeader("PRIME NUMBERS DETECTOR");

  if (size == 0) {
    printf("  [EMPTY] Array is empty.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();

  int primeCount = 0;
  printf("  Detected Prime Numbers:\n");
  for (int i = 0; i < size; i++) {
    if (isPrime(arr[i])) {
      printf("  -> Index [%d] = %d\n", i, arr[i]);
      primeCount++;
    }
  }

  if (primeCount == 0) {
    printf("  [NONE] No prime numbers found in the array.\n");
  } else {
    printf("\n  Total Prime Numbers Found: %d\n", primeCount);
  }

  pauseScreen();
}

/* ========================================================================= */
/* MODULE 4: ARRAY TRANSFORMATIONS                                           */
/* ========================================================================= */
void transformationsMenu() {
  while (1) {
    printHeader("MODULE: ARRAY TRANSFORMATIONS");
    displayArray();
    printDivider();
    printf("  [1] Reverse Array (In-Place)\n");
    printf("  [2] Rotate Array Left  (by k positions)\n");
    printf("  [3] Rotate Array Right (by k positions)\n");
    printf("  [4] Shuffle / Randomize Elements (Fisher-Yates)\n");
    printf("  [5] Return to Main Menu\n");
    printDivider();

    int choice = readIntBounded("  Select transformation (1-5): ", 1, 5);
    switch (choice) {
    case 1:
      reverseArray();
      break;
    case 2:
      rotateArrayLeft();
      break;
    case 3:
      rotateArrayRight();
      break;
    case 4:
      shuffleArray();
      break;
    case 5:
      return;
    }
  }
}

void reverseArray() {
  printHeader("REVERSE ARRAY");

  if (size <= 1) {
    printf("  [NOTE] Array has %d element(s). Reversal has no effect.\n", size);
    pauseScreen();
    return;
  }

  reverseSubarray(arr, 0, size - 1);
  printf("  [SUCCESS] Array reversed in-place!\n");
  displayArray();
  pauseScreen();
}

void rotateArrayLeft() {
  printHeader("ROTATE ARRAY LEFT");

  if (size <= 1) {
    printf("  [NOTE] Array has %d element(s). Rotation has no effect.\n", size);
    pauseScreen();
    return;
  }

  displayArray();
  int k = readIntBounded("  Enter number of steps to rotate Left: ", 1, 100000);
  k = k % size;

  if (k == 0) {
    printf("  [NOTE] Shift count is multiple of array size. No movement.\n");
  } else {
    /* Rotate left by k using 3-reversals method */
    reverseSubarray(arr, 0, k - 1);
    reverseSubarray(arr, k, size - 1);
    reverseSubarray(arr, 0, size - 1);
    printf("\n  [SUCCESS] Rotated array Left by %d position(s).\n", k);
  }

  displayArray();
  pauseScreen();
}

void rotateArrayRight() {
  printHeader("ROTATE ARRAY RIGHT");

  if (size <= 1) {
    printf("  [NOTE] Array has %d element(s). Rotation has no effect.\n", size);
    pauseScreen();
    return;
  }

  displayArray();
  int k =
      readIntBounded("  Enter number of steps to rotate Right: ", 1, 100000);
  k = k % size;

  if (k == 0) {
    printf("  [NOTE] Shift count is multiple of array size. No movement.\n");
  } else {
    /* Rotate right by k using 3-reversals method */
    reverseSubarray(arr, 0, size - 1);
    reverseSubarray(arr, 0, k - 1);
    reverseSubarray(arr, k, size - 1);
    printf("\n  [SUCCESS] Rotated array Right by %d position(s).\n", k);
  }

  displayArray();
  pauseScreen();
}

void shuffleArray() {
  printHeader("SHUFFLE ARRAY (FISHER-YATES)");

  if (size <= 1) {
    printf("  [NOTE] Array has %d element(s). Shuffle has no effect.\n", size);
    pauseScreen();
    return;
  }

  for (int i = size - 1; i > 0; i--) {
    int j = rand() % (i + 1);
    swapElements(&arr[i], &arr[j]);
  }

  printf("  [SUCCESS] Elements randomly shuffled!\n");
  displayArray();
  pauseScreen();
}

/* ========================================================================= */
/* MODULE 5: CLEANING & FILTERING                                            */
/* ========================================================================= */
void cleaningFilteringMenu() {
  while (1) {
    printHeader("MODULE: CLEANING & FILTERING");
    displayArray();
    printDivider();
    printf("  [1] Remove Duplicate Elements (Keep Unique Only)\n");
    printf("  [2] Filter Elements (Even, Odd, Threshold, etc.)\n");
    printf("  [3] Return to Main Menu\n");
    printDivider();

    int choice = readIntBounded("  Select option (1-3): ", 1, 3);
    switch (choice) {
    case 1:
      removeDuplicates();
      break;
    case 2:
      filterArray();
      break;
    case 3:
      return;
    }
  }
}

void removeDuplicates() {
  printHeader("REMOVE DUPLICATES");

  if (size <= 1) {
    printf("  [NOTE] Array has %d element(s). No duplicates possible.\n", size);
    pauseScreen();
    return;
  }

  displayArray();
  int initialSize = size;
  int writeIndex = 0;

  for (int i = 0; i < size; i++) {
    int isDup = 0;
    for (int j = 0; j < writeIndex; j++) {
      if (arr[i] == arr[j]) {
        isDup = 1;
        break;
      }
    }
    if (!isDup) {
      arr[writeIndex++] = arr[i];
    }
  }

  size = writeIndex;
  int removed = initialSize - size;

  if (removed == 0) {
    printf("\n  [NO DUPLICATES] Array already contains all unique elements.\n");
  } else {
    printf("\n  [SUCCESS] Removed %d duplicate(s)! Array now contains only "
           "unique elements.\n",
           removed);
  }

  displayArray();
  pauseScreen();
}

void filterArray() {
  printHeader("FILTER ARRAY ELEMENTS");

  if (size == 0) {
    printf("  [EMPTY] Array is empty.\n");
    pauseScreen();
    return;
  }

  displayArray();
  printDivider();
  printf("  [1] Keep Only Even Numbers\n");
  printf("  [2] Keep Only Odd Numbers\n");
  printf("  [3] Keep Only Positive Numbers (> 0)\n");
  printf("  [4] Keep Only Negative Numbers (< 0)\n");
  printf("  [5] Keep Elements Greater Than Threshold (X)\n");
  printf("  [6] Keep Elements Less Than Threshold (X)\n");
  printf("  [7] Cancel\n");
  printDivider();

  int choice = readIntBounded("  Select filter criteria (1-7): ", 1, 7);
  if (choice == 7)
    return;

  int threshold = 0;
  if (choice == 5 || choice == 6) {
    threshold = readInt("  Enter threshold value (X): ");
  }

  int writeIdx = 0;
  for (int i = 0; i < size; i++) {
    int keep = 0;
    switch (choice) {
    case 1:
      keep = (arr[i] % 2 == 0);
      break;
    case 2:
      keep = (arr[i] % 2 != 0);
      break;
    case 3:
      keep = (arr[i] > 0);
      break;
    case 4:
      keep = (arr[i] < 0);
      break;
    case 5:
      keep = (arr[i] > threshold);
      break;
    case 6:
      keep = (arr[i] < threshold);
      break;
    }
    if (keep) {
      arr[writeIdx++] = arr[i];
    }
  }

  int dropped = size - writeIdx;
  size = writeIdx;

  printf("\n  [FILTER APPLIED] Kept %d element(s), dropped %d element(s).\n",
         size, dropped);
  displayArray();
  pauseScreen();
}

/* ========================================================================= */
/* MODULE 6: BULK GENERATION & CONVENIENCE                                    */
/* ========================================================================= */
void bulkOperationsMenu() {
  while (1) {
    printHeader("MODULE: BULK GENERATION & INPUT");
    displayArray();
    printDivider();
    printf("  [1] Fill Array with Random Numbers\n");
    printf("  [2] Batch Add Multiple Numbers (Single-Line Space-Separated)\n");
    printf("  [3] Return to Main Menu\n");
    printDivider();

    int choice = readIntBounded("  Select option (1-3): ", 1, 3);
    switch (choice) {
    case 1:
      fillRandom();
      break;
    case 2:
      batchAdd();
      break;
    case 3:
      return;
    }
  }
}

void fillRandom() {
  printHeader("FILL WITH RANDOM NUMBERS");

  int available = MAX_CAPACITY - size;
  if (available <= 0) {
    printf("  [FULL] Array is already at maximum capacity.\n");
    pauseScreen();
    return;
  }

  printf("  Currently free slots in array: %d\n", available);
  int count =
      readIntBounded("  How many random numbers to generate? ", 1, available);
  int minVal = readInt("  Enter minimum range value: ");
  int maxVal = readInt("  Enter maximum range value: ");

  if (minVal > maxVal) {
    swapElements(&minVal, &maxVal);
  }

  int range = (maxVal - minVal) + 1;
  for (int i = 0; i < count; i++) {
    int r = minVal + (rand() % range);
    arr[size++] = r;
  }

  printf("\n  [SUCCESS] Generated and appended %d random numbers!\n", count);
  displayArray();
  pauseScreen();
}

void batchAdd() {
  printHeader("BATCH ADD MULTIPLE NUMBERS");

  int available = MAX_CAPACITY - size;
  if (available <= 0) {
    printf("  [FULL] Array is full.\n");
    pauseScreen();
    return;
  }

  printf("  Enter integers separated by spaces on a single line (e.g., 10 25 "
         "-3 42 99).\n");
  printf("  Available slots remaining: %d\n\n", available);

  char line[512];
  readLine(line, sizeof(line), "  Input: ");

  char *p = line;
  int addedCount = 0;

  while (*p && size < MAX_CAPACITY) {
    while (*p && isspace((unsigned char)*p))
      p++;
    if (*p == '\0')
      break;

    char *endptr;
    long val = strtol(p, &endptr, 10);
    if (p == endptr) {
      /* Not a valid number, skip token */
      while (*p && !isspace((unsigned char)*p))
        p++;
    } else {
      arr[size++] = (int)val;
      addedCount++;
      p = endptr;
    }
  }

  printf("\n  [SUCCESS] Successfully added %d number(s) to the array.\n",
         addedCount);
  displayArray();
  pauseScreen();
}

/* ========================================================================= */
/* MODULE 7: FILE PERSISTENCE                                                */
/* ========================================================================= */
void filePersistenceMenu() {
  while (1) {
    printHeader("MODULE: FILE PERSISTENCE");
    displayArray();
    printDivider();
    printf("  [1] Save Current Array to File\n");
    printf("  [2] Load Array from File\n");
    printf("  [3] Return to Main Menu\n");
    printDivider();

    int choice = readIntBounded("  Select option (1-3): ", 1, 3);
    switch (choice) {
    case 1:
      saveToFile();
      break;
    case 2:
      loadFromFile();
      break;
    case 3:
      return;
    }
  }
}

void saveToFile() {
  printHeader("SAVE ARRAY TO FILE");

  if (size == 0) {
    printf("  [NOTE] The array is currently empty. Saving will produce an "
           "empty file.\n");
  }

  char filename[128];
  printf("  Enter filename to save [Default: %s]: ", DEFAULT_SAVE_FILE);
  readLine(filename, sizeof(filename), "");
  if (strlen(filename) == 0) {
    strcpy(filename, DEFAULT_SAVE_FILE);
  }

  FILE *fp = fopen(filename, "w");
  if (!fp) {
    printf("\n  [ERROR] Could not open file '%s' for writing!\n", filename);
    pauseScreen();
    return;
  }

  fprintf(fp, "%d\n", size);
  for (int i = 0; i < size; i++) {
    fprintf(fp, "%d\n", arr[i]);
  }
  fclose(fp);

  printf("\n  [SUCCESS] Saved %d element(s) to file '%s'.\n", size, filename);
  pauseScreen();
}

void loadFromFile() {
  printHeader("LOAD ARRAY FROM FILE");

  char filename[128];
  printf("  Enter filename to load [Default: %s]: ", DEFAULT_SAVE_FILE);
  readLine(filename, sizeof(filename), "");
  if (strlen(filename) == 0) {
    strcpy(filename, DEFAULT_SAVE_FILE);
  }

  FILE *fp = fopen(filename, "r");
  if (!fp) {
    printf("\n  [ERROR] Could not open file '%s' (file may not exist)!\n",
           filename);
    pauseScreen();
    return;
  }

  int fileCount = 0;
  if (fscanf(fp, "%d", &fileCount) != 1) {
    printf("\n  [ERROR] Invalid file format in '%s'.\n", filename);
    fclose(fp);
    pauseScreen();
    return;
  }

  if (fileCount > MAX_CAPACITY) {
    printf("\n  [WARNING] File contains %d elements, exceeding capacity (%d). "
           "Only first %d will load.\n",
           fileCount, MAX_CAPACITY, MAX_CAPACITY);
    fileCount = MAX_CAPACITY;
  }

  size = 0;
  for (int i = 0; i < fileCount; i++) {
    int val;
    if (fscanf(fp, "%d", &val) == 1) {
      arr[size++] = val;
    } else {
      break;
    }
  }
  fclose(fp);

  printf("\n  [SUCCESS] Successfully loaded %d element(s) from '%s'!\n", size,
         filename);
  displayArray();
  pauseScreen();
}
