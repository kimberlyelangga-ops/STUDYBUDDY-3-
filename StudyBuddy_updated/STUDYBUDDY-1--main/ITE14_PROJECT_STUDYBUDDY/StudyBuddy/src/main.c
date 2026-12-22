#include "engine.h"

#define DATA_FILE "data/sessions.txt"

/* Removes records[i] by shifting the rest left. */
static void removeAt(Record records[], int *n, int i) {
    for (int j = i; j < *n - 1; j++) records[j] = records[j + 1];
    (*n)--;
}

/* Loads the data file; duplicate IDs are dropped. Also fills the hash table if given. */
static int loadAll(Record records[], HashTable *ht, int verbose) {
    int n = loadRecords(DATA_FILE, records, MAX_RECORDS);
    int dupes = 0;
    for (int i = 0; i < n; i++) {
        if (ht != NULL && !hashInsert(ht, records[i])) {   /* drop duplicate IDs */
            removeAt(records, &n, i);
            i--; dupes++;
        }
    }
    if (verbose) {
        printf("Loaded %d records from %s", n, DATA_FILE);
        if (dupes) printf(" (%d duplicate IDs skipped)", dupes);
        printf(".\n");
    }
    return n;
}

int main(int argc, char **argv) {
    Record records[MAX_RECORDS];
    int n;

    /* ./StudyBuddy --bench  prints every experiment (for the report) and exits.
       Redirect it to keep the numbers:  ./StudyBuddy --bench > results.txt  */
    if (argc > 1 && strcmp(argv[1], "--bench") == 0) {
        n = loadAll(records, NULL, 0);
        runAllExperiments(records, n);
        return 0;
    }

    HashTable *ht = createHashTable(5); /* Small bucket size (5) to clearly show collisions */
    if (ht == NULL) { fprintf(stderr, "Out of memory.\n"); return 1; }
    n = loadAll(records, ht, 1);

    int choice;
    while (1) {
        printf("\n================ STUDYBUDDY (ITE 14) ================\n");
        printf("  1. View All Sessions\n");
        printf("  2. Add Session (Array + Hash Insert)\n");
        printf("  3. Delete Session (Array + Hash Delete)\n");
        printf("  4. Search Comparison (Linear vs Binary + Decision)\n");
        printf("  5. Sort Sessions & Compare All Sorting Algorithms\n");
        printf("  6. Hash Table & Load Factor Experiment\n");
        printf("  7. Allocate Study Time (Greedy vs Divide & Conquer)\n");
        printf("  8. Run All Experiments (scaling tables for the report)\n");
        printf("  0. Exit\n");

        if (!readInt("Choice: ", 0, 8, &choice)) break;   /* EOF ends the program */
        if (choice == 0) break;

        if (choice == 1) {
            printTable(records, n);
        }
        else if (choice == 2) {
            if (n >= MAX_RECORDS) { printf("Full!\n"); continue; }
            Record r;
            memset(&r, 0, sizeof(r));
            if (!readInt("  ID: ", 0, 999999, &r.id)) break;
            if (!readText("  Subject: ", r.subject, STR_LEN)) break;
            if (!readText("  Topic: ", r.topic, STR_LEN)) break;
            if (!readInt("  Priority (1-5): ", 1, 5, &r.priority)) break;
            if (!readInt("  Days Left: ", 0, 365, &r.daysLeft)) break;
            if (!readInt("  Duration (mins): ", 1, 1440, &r.duration)) break;

            if (hashInsert(ht, r)) {
                records[n++] = r;
                printf("Added!\n");
            } else {
                printf("Error: Duplicate ID!\n");
            }
        }
        else if (choice == 3) {
            int id;
            if (!readInt("  Enter ID to delete: ", 0, 999999, &id)) break;
            if (hashDelete(ht, id)) {
                for (int i = 0; i < n; i++) {
                    if (records[i].id == id) { removeAt(records, &n, i); break; }
                }
                printf("Deleted ID %d from Array and Hash Table.\n", id);
            } else {
                printf("ID not found.\n");
            }
        }
        else if (choice == 4) {
            int id, probes = 0;
            if (!readInt("  Enter ID to search: ", 0, 999999, &id)) break;

            int expectedSearches;

if (!readInt(
        "  Expected number of searches on this list: ",
        1, 100000,
        &expectedSearches
    )) break;

decideSearchStrategy(records, n, id, expectedSearches);

            /* Also compare Linear vs Binary directly if sorted, plus Hash O(1) */
            CmpCtx sLin = {0, 0}, sBin = {0, 0}, sRec = {0, 0};
            linearSearch(records, n, id, &sLin);
            printf("  [Direct Linear Search]        Comparisons: %ld\n", sLin.comparisons);

            if (isSortedById(records, n)) {
                binarySearch(records, n, id, &sBin);
                binarySearchRecursive(records, 0, n - 1, id, &sRec);
                printf("  [Direct Binary (iterative)]   Comparisons: %ld\n", sBin.comparisons);
                printf("  [Direct Binary (recursive)]   Comparisons: %ld\n", sRec.comparisons);
            } else {
                printf("  [Direct Binary Search] Skipped (Run Option 5 first to sort by ID!)\n");
            }

            Record *hFound = hashSearch(ht, id, &probes);
            printf("  [Hash Table Lookup]           %s in %d bucket probe(s) (O(1) expected)\n",
                   hFound ? "Found" : "Not Found", probes);
        }
        else if (choice == 5) {
            runSortBenchmark(records, n);

            /* Actually sort the main array by ID so Binary Search works afterward */
            CmpCtx dummy = {0, 0};
            mergeSort(records, 0, n - 1, SORT_BY_ID, &dummy);
            printf("\nMain list is now sorted by ID (you can now test Binary Search in Option 4!).\n");
            printTable(records, n);
        }
        else if (choice == 6) {
            printHashStats(ht);
            int newSize;
            if (!readInt("\nTest different bucket count to see Load Factor change (0 to skip): ",
                         0, 100000, &newSize)) break;
            if (newSize > 0) {
                if (hashRehash(ht, newSize)) printHashStats(ht);
                else printf("Could not resize the table.\n");
            }
        }
        else if (choice == 7) {
            int mins;
            if (!readInt("  Enter available study minutes (e.g., 180): ", 1, 100000, &mins)) break;

            long greedyComps = 0, dcCalls = 0, dpOps = 0;
            double gVal = greedyAllocate(records, n, mins, &greedyComps);
            double dpVal = dpAllocate(records, n, mins, &dpOps);

            printf("\n=== GREEDY vs DIVIDE-AND-CONQUER COMPARISON ===\n");
            printf("  Greedy (best value per minute first): Value = %.2f | Comparisons = %ld (O(n log n))\n", gVal, greedyComps);
            if (n <= DC_MAX_N) {
                double dcVal = dcAllocate(records, n - 1, mins, &dcCalls);
                printf("  Divide & Conquer (exact)            : Value = %.2f | Recursive Calls = %ld (O(2^n))\n", dcVal, dcCalls);
            } else {
                printf("  Divide & Conquer (exact)            : skipped, n = %d > %d would need about 2^n calls\n", n, DC_MAX_N);
            }
            printf("  Dynamic Programming (exact)         : Value = %.2f | Operations = %ld (O(n * minutes))\n", dpVal, dpOps);
            printf("  Takeaway: the exact methods give the best possible value for whole sessions;\n");
            printf("            Greedy is fastest but %s here.\n",
                   dpVal - gVal > 1e-9 ? "falls short" : "happens to match the optimum");
        }
        else if (choice == 8) {
            runAllExperiments(records, n);
        }
    }

    freeHashTable(ht);
    return 0;
}
