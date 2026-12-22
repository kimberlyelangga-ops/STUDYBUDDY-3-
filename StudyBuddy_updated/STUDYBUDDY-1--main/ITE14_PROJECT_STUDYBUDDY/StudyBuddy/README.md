# StudyBuddy: Study Session Scheduling and Optimization System

A console application written in C. It stores study sessions, searches and sorts them, retrieves them through a hash table, and chooses which sessions fit into limited study time using Greedy and Divide-and-Conquer strategies. It also measures how the algorithms perform.

## Requirements

- GCC (MinGW-w64 on Windows, or gcc on Linux/macOS)
- Git
- Optional: `make` (`mingw32-make` on Windows)

## Build and run

From the project root (the folder that contains `src/` and `include/`):

```
gcc -Wall -Wextra -std=c99 -Iinclude src/*.c -o StudyBuddy
```

| System                   | Run                 |
| ------------------------ | ------------------- |
| Linux / macOS / Git Bash | `./StudyBuddy`      |
| Windows PowerShell       | `.\StudyBuddy.exe`  |

Always run the program from the project root, because it reads `data/sessions.txt`.

With `make`:

| Command      | What it does                                        |
| ------------ | --------------------------------------------------- |
| `make`       | Builds `StudyBuddy` from every file in `src/`       |
| `make run`   | Builds, then starts the program                     |
| `make bench` | Builds, then prints every experiment table          |
| `make test`  | Builds and runs every `tests/test_*.c`              |
| `make test-asan` | Same tests with AddressSanitizer + UBSan        |
| `make clean` | Deletes built files                                 |

`make run`, `make bench`, `make test` and `make clean` use Unix-style commands. On Windows, use Git Bash or WSL for them.

## Project structure

```
StudyBuddy/
├── include/        Header files (declarations and shared types)
│   ├── engine.h        Includes every module
│   ├── record.h        Record struct + CmpCtx (shared by everyone)
│   ├── search.h  sort.h  hash.h  allocation.h  benchmark.h
├── src/            main.c  record.c  search.c  sort.c  hash.c  allocation.c  benchmark.c
├── tests/          test_search.c  test_sort.c  test_hash.c  test_allocation.c  test_record.c
├── data/           sessions.txt
├── docs/           Proposal, report, presentation
├── Makefile
└── README.md
```

The folder name must be lowercase `include`. Linux and macOS treat `Include` and `include` as different folders.

## Who owns what

| Role | Member | Responsibility | Files |
| ---- | ------ | -------------- | ----- |
| A: Search Architect | Elangga | Linear and binary search, and the decision framework for when to use each | `search.h`, `search.c`, `tests/test_search.c` |
| B: Sort & Measure Engineer | Legaspi | All four sorts, the performance measurement harness, and reporting | `sort.h`, `sort.c`, `benchmark.h`, `benchmark.c`, `tests/test_sort.c` |
| C: Hash & Integration Lead | De Leon | Hash table and collision strategy, integration of all modules, and the CO/PO/HW mapping narrative | `hash.h`, `hash.c`, `record.h`, `record.c`, `engine.h`, `main.c`, `tests/test_hash.c` |
| D: Divide-and-Conquer & Greedy Analyst | Reyes | Constrained subproblem (study-time allocation) and its Greedy and Divide-and-Conquer implementations | `allocation.h`, `allocation.c`, `tests/test_allocation.c` |

## Agreed interfaces

```
int  linearSearch(Record arr[], int n, int targetId, CmpCtx *st);
int  binarySearch(Record arr[], int n, int targetId, CmpCtx *st);          /* iterative */
int  binarySearchRecursive(Record arr[], int low, int high, int targetId, CmpCtx *st);
SearchStrategy chooseSearchStrategy(Record arr[], int n, int expectedSearches); /* pure decision */
void decideSearchStrategy(Record arr[], int n, int targetId);             /* explains + searches */

/* last argument key: SORT_BY_ID, SORT_BY_PRIORITY or SORT_BY_DENSITY */
void insertionSort(Record arr[], int n, int key, CmpCtx *st);
void mergeSort(Record arr[], int left, int right, int key, CmpCtx *st);    /* recursive */
void mergeSortIterative(Record arr[], int n, int key, CmpCtx *st);         /* bottom-up */
void heapSort(Record arr[], int n, int key, CmpCtx *st);
void quickSort(Record arr[], int low, int high, int key, CmpCtx *st);      /* last-element pivot */
void quickSortMedian3(Record arr[], int low, int high, int key, CmpCtx *st);

HashTable* createHashTable(int size);      /* HashTable is opaque: see hash.h */
int        hashInsert(HashTable *ht, Record r);
Record*    hashSearch(HashTable *ht, int id, int *probes);
int        hashDelete(HashTable *ht, int id);
int        hashRehash(HashTable *ht, int newSize);
void       printHashStats(HashTable *ht);
void       freeHashTable(HashTable *ht);
/* accessors: hashCount, hashSize, hashCollisions, hashLoadFactor, hashMaxChain, hashEmptyBuckets */

double greedyAllocate(Record arr[], int n, int capMinutes, long *comps);  /* by value density */
double greedyValue(Record arr[], int n, int capMinutes, int order, long *comps); /* silent */
double dcAllocate(Record arr[], int index, int capMinutes, long *calls);  /* exact, O(2^n) */
double dpAllocate(Record arr[], int n, int capMinutes, long *ops);        /* exact, O(n * minutes) */
```

Execution time is measured in `benchmark.c` with `clock()`. The sorting and search modules only count comparisons and swaps (for Insertion Sort a "swap" is one element shift; for Merge Sort it is one element copied to the output).

Information hiding: `HashTable` is an opaque type (its fields and nodes are defined only in `hash.c`), so the collision strategy can change without touching any other file. `Record` is public by design because it is the shared data type.

## Experiments for the report

`./StudyBuddy --bench` (or menu option 8, or `make bench`) prints all of these. Counts are reproducible because the generated data uses a fixed seed; timings depend on the machine, so run it on the computer you will present from.

| Section | What it shows | Brief requirement |
| ------- | ------------- | ----------------- |
| Sorting scaling | 6 sorts (recursive and iterative Merge, two Quick Sorts) at n = 500 to 8000 on random, sorted and reversed input: time, comparisons, and the growth when n doubles | CO2 evidence, CO3 Big-O/Theta/Omega, iterative vs recursive |
| Search scaling | Linear, iterative Binary, recursive Binary and hash lookups at n = 1000, 10000, 100000, plus when sorting first pays off | Search decision framework |
| Hash experiment | Load factors 0.25 to 8 (measured vs 1 + a/2 theory), key patterns vs bucket count, rehash | Hashing at varying load factors |
| Allocation | Greedy (two rules) vs Divide-and-Conquer vs DP on your data, on 500 random instances, and the cost of exactness | Divide-and-Conquer vs Greedy |

## Data file format

`data/sessions.txt` has one session per line:

```
# ID|subject|topic|priority|daysLeft|duration
105|Data Structures|Hash Tables|5|2|90
```

Blank lines and lines starting with `#` are ignored. Malformed lines and out-of-range values (priority must be 1 to 5, daysLeft at least 0, duration at least 1) are skipped with a message. Session IDs must be unique; duplicates are skipped at startup. At most 100 sessions are loaded.

## Team rules

1. Everyone uses the same `Record` struct from `record.h`.
2. Do not edit another member's `.c` or `.h` file without coordinating.
3. Test your module on its own before integration (`tests/test_<module>.c`).
4. Every function must be declared in its header file.
5. Work on your own branch. Do not push unfinished or untested code to `main`.
6. Binary Search needs data sorted by ID. Option 5 in the menu sorts the main list by ID.
7. Do not commit built programs (`.exe`, `StudyBuddy`); `.gitignore` already excludes them.

### Git workflow

```
git checkout -b feature/search
git add src/search.c include/search.h
git commit -m "Add linear and binary search"
git push -u origin feature/search
```

Before you start work each day: `git checkout main`, then `git pull`.

## Known limitations

- Single user, local only, text-mode interface.
- Sessions added or deleted in the menu are not saved back to `data/sessions.txt`.
- Divide-and-Conquer allocation is exponential (O(2^n) calls), so the menu skips it above `DC_MAX_N` (25) sessions and shows the DP result instead.
- Greedy allocation is not always optimal for whole sessions; `tests/test_allocation.c` contains a small counterexample.
- Hashing uses separate chaining only (no open addressing) and does not resize on its own; call `hashRehash` to resize.
