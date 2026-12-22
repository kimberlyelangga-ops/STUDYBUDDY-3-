#include "engine.h"

/* log2 without <math.h> (keeps the build command free of -lm).
   Exact at powers of two, within 0.09 elsewhere: plenty for a cost model. */
static double log2Approx(double x) {
    double e = 0.0;
    while (x >= 2.0) { x /= 2.0; e += 1.0; }
    while (x < 1.0)  { x *= 2.0; e -= 1.0; }
    return e + (x - 1.0);
}

/* Linear Search: O(n) - works on unsorted or sorted arrays */
int linearSearch(Record arr[], int n, int targetId, CmpCtx *st) {
    for (int i = 0; i < n; i++) {
        st->comparisons++;
        if (arr[i].id == targetId) return i;
    }
    return -1;
}

/* Binary Search (iterative): O(log n), O(1) space - requires array sorted by ID */
int binarySearch(Record arr[], int n, int targetId, CmpCtx *st) {
    int low = 0, high = n - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        st->comparisons++;
        if (arr[mid].id == targetId) return mid;
        if (arr[mid].id < targetId)  low = mid + 1;
        else                         high = mid - 1;
    }
    return -1;
}

/* Binary Search (recursive): same O(log n) comparisons, but O(log n) stack frames */
int binarySearchRecursive(Record arr[], int low, int high, int targetId, CmpCtx *st) {
    if (low > high) return -1;
    int mid = low + (high - low) / 2;
    st->comparisons++;
    if (arr[mid].id == targetId) return mid;
    if (arr[mid].id < targetId)
        return binarySearchRecursive(arr, mid + 1, high, targetId, st);
    return binarySearchRecursive(arr, low, mid - 1, targetId, st);
}

const char *strategyName(SearchStrategy s) {
    switch (s) {
        case STRATEGY_LINEAR:           return "LINEAR SEARCH";
        case STRATEGY_BINARY:           return "BINARY SEARCH";
        case STRATEGY_SORT_THEN_BINARY: return "SORT THEN BINARY SEARCH";
    }
    return "UNKNOWN";
}

SearchStrategy chooseSearchStrategy(Record arr[], int n, int expectedSearches) {
    if (n <= 1) return STRATEGY_LINEAR;
    if (expectedSearches < 1) expectedSearches = 1;

    double k      = (double)expectedSearches;
    double linear = k * (n / 2.0);
    double bin    = k * log2Approx((double)n + 1.0);

    if (isSortedById(arr, n))
        return (bin < linear) ? STRATEGY_BINARY : STRATEGY_LINEAR;

    /* Unsorted: binary search is only valid after paying for a sort. */
    double sortThenBin = n * log2Approx((double)n) + bin;
    return (sortThenBin < linear) ? STRATEGY_SORT_THEN_BINARY : STRATEGY_LINEAR;
}

/* Explains the decision for a single lookup, then performs it. */

/* Explains the decision, then performs the selected strategy. */
void decideSearchStrategy(
    Record arr[],
    int n,
    int targetId,
    int expectedSearches
) {
    CmpCtx st = {0, 0};
    SearchStrategy s = chooseSearchStrategy(arr, n, expectedSearches);
    int idx = -1;

    printf("\n--- Search Strategy Decision ---\n");
    printf("Number of records: %d\n", n);
    printf("Expected searches: %d\n", expectedSearches);
    printf("Currently sorted: %s\n",
           isSortedById(arr, n) ? "yes" : "no");

    if (s == STRATEGY_BINARY) {

        printf("Selected: BINARY SEARCH\n");
        printf("Reason: Data is already sorted by ID.\n");

        idx = binarySearch(arr, n, targetId, &st);

    }
    else if (s == STRATEGY_SORT_THEN_BINARY) {

        printf("Selected: SORT THEN BINARY SEARCH\n");
        printf("Reason: Sorting is worthwhile for repeated searches.\n");

        CmpCtx sortStats = {0, 0};

        mergeSort(arr, 0, n - 1, SORT_BY_ID, &sortStats);

        printf("Records sorted successfully by ID.\n");

        idx = binarySearch(arr, n, targetId, &st);

        printf("Sorting comparisons (one-time cost): %ld\n", sortStats.comparisons);

    }
    else {

        printf("Selected: LINEAR SEARCH\n");
        printf("Reason: Linear Search has the lower estimated cost.\n");

        idx = linearSearch(arr, n, targetId, &st);
    }

    printf("Result: %s\n", idx != -1 ? "Found" : "Not Found");
    printf("Search comparisons: %ld\n", st.comparisons);
}

