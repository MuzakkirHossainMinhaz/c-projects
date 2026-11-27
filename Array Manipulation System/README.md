# Array Manipulation System

An interactive console program in C designed to explore and practice foundational array data structure operations. I built this to visualize how element shifting, searching algorithms, sorting mechanisms, and statistical calculations work under the hood in a contiguous block of memory.

---

## Features & Modules

The application is structured into 8 modular menus designed for quick access and clean visualization:

### 1. Basic Operations

- **Add Element (Append)**: Appends a number to the end of the array.
- **Insert Element**: Inserts an integer at any valid index (`0` to `size`), shifting trailing elements right.
- **Edit Element**: Updates the value at a chosen index in-place.
- **Delete Element**:
  - Delete by index (shifts remaining elements left).
  - Delete first occurrence of a value.
  - Delete all occurrences of a value.
- **Clear Array**: Resets array size to 0 with confirmation (`y/N`).

### 2. Visual Array Display

- Formatted ASCII cell grid displaying indices (`[ 0]`, `[ 1]`, ...) aligned over value boxes (`|   45 |   12 | ...`).
- Automatically breaks into 10-column rows so large arrays never wrap awkwardly in the terminal.
- Displays current size, capacity (100 elements), and free slot counts.

### 3. Search & Sort

- **Linear Search ($O(n)$)**: Finds and lists all matching index positions for a target value.
- **Binary Search ($O(\log n)$)**: Fast search that checks if the array is sorted ascending; if not, automatically sorts it ascending first and reports the match index and comparison count.
- **Sorting**: Bubble sort in **Ascending** or **Descending** order.

### 4. Mathematical & Advanced Statistics

- **Full Metrics Overview**: One-stop breakdown of size, min, max, range, sum, average, even/odd count, positive/negative/zero count, and sorted status.
- **Maximum & Minimum**: Locates max and min values along with all occurrence indices and total counts.
- **Sum & Average**: Computes total sum ($\Sigma$) and average ($\mu$).
- **Median & Mode**: Calculates the statistical median (using a temporary sorted copy without altering the original array) and identifies the most frequent element(s) or reports if no unique mode exists.
- **Second Maximum & Second Minimum**: Finds the second-highest and second-lowest distinct elements in $O(n)$ time.
- **Unique Elements & Frequency Table**: Displays an aligned table of each unique number, its occurrence count, and total unique count.
- **Prime Numbers Detector**: Scans the array and reports all prime numbers with their indices and total count.

### 5. Array Transformations

- **Reverse Array**: Reverses elements in-place with $O(n)$ two-pointer swapping.
- **Rotate Left (Cyclic)**: Shifts elements left by $k$ positions using the 3-reversal algorithm.
- **Rotate Right (Cyclic)**: Shifts elements right by $k$ positions using the 3-reversal algorithm.
- **Shuffle / Randomize**: Uses the Fisher-Yates shuffle algorithm to randomly reorder elements.

### 6. Data Cleaning & Filtering

- **Remove Duplicates**: In-place deduplication that keeps only the first occurrence of each number and shifts subsequent elements.
- **Filter Elements**:
  - Keep only Even numbers
  - Keep only Odd numbers
  - Keep only Positive numbers ($> 0$)
  - Keep only Negative numbers ($< 0$)
  - Keep elements greater than a threshold ($> X$)
  - Keep elements less than a threshold ($< X$)

### 7. Bulk Generation & Convenience

- **Fill with Random Numbers**: Rapidly populate $N$ slots with random numbers within any chosen range $[min, max]$.
- **Batch Add**: Paste or type multiple space-separated integers on a single line (e.g. `10 25 -3 42 99`) to add them all at once.

### 8. File Persistence

- **Save to File**: Exports the current array state to `array_data.txt` (or a custom filename).
- **Load from File**: Imports saved arrays back across sessions with automatic size and bounds validation.

---

## Project Structure

```text
Array Manipulation System/
├── ArrayManipulation.c    # Main C source file containing all operations & UI
├── ArrayManipulation.exe  # Compiled executable binary (Windows)
├── array_data.txt         # Saved array data file
└── README.md              # Project documentation
```

---

## How to Compile and Run

### Prerequisites

- Windows OS
- GCC compiler (MinGW or MinGW-w64)

### 1. Compile

Open your terminal in this directory and run:

```bash
gcc -Wall -Wextra ArrayManipulation.c -o ArrayManipulation.exe
```

### 2. Run

```bash
.\ArrayManipulation.exe
```

---

## Visual Example

Default initial array on startup (`45, 12, 89, 34, 67`):

```text
  VISUAL ARRAY REPRESENTATION:
  Index:   [ 0]   [ 1]   [ 2]   [ 3]   [ 4] 
         +------+------+------+------+------+
  Value: |   45 |   12 |   89 |   34 |   67 |
         +------+------+------+------+------+

  Size: 5 | Capacity: 100 | Free Slots: 95
```
