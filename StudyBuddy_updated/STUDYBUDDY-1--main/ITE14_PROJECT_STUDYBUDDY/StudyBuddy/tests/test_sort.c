#include <assert.h>
#include "engine.h"

typedef void (*SortFn)(Record *, int, int, CmpCtx *);

static void doInsertion(Record *a, int n, int key, CmpCtx *s) { insertionSort(a, n, key, s); }
static void doMerge(Record *a, int n, int key, CmpCtx *s)     { mergeSort(a, 0, n - 1, key, s); }
static void doMergeIter(Record *a, int n, int key, CmpCtx *s) { mergeSortIterative(a, n, key, s); }
static void doHeap(Record *a, int n, int key, CmpCtx *s)      { heapSort(a, n, key, s); }
static void doQuick(Record *a, int n, int key, CmpCtx *s)     { quickSort(a, 0, n - 1, key, s); }
static void doQuickM3(Record *a, int n, int key, CmpCtx *s)   { quickSortMedian3(a, 0, n - 1, key, s); }

static const SortFn ALGS[6] = {doInsertion, doMerge, doMergeIter, doHeap, doQuick, doQuickM3};
static const char  *NAMES[6] = {"insertion", "merge", "merge-iter", "heap", "quick", "quick-m3"};

static unsigned long long seed = 99;
static unsigned rnd(void) {
    seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned)(seed >> 33);
}

static Record *makeData(int n, int mode) {   /* 0 random (with duplicates), 1 sorted, 2 reversed, 3 all equal */
    Record *a = (Record *)malloc((size_t)(n > 0 ? n : 1) * sizeof(Record));
    assert(a != NULL);
    for (int i = 0; i < n; i++) {
        memset(&a[i], 0, sizeof(Record));
        a[i].id = mode == 0 ? (int)(rnd() % 500) : mode == 1 ? i : mode == 2 ? n - i : 7;
        a[i].priority = 1 + (int)(rnd() % 5);
        a[i].daysLeft = (int)(rnd() % 15);
        a[i].duration = 15 + (int)(rnd() % 100);
    }
    return a;
}

static long long checksum(const Record *a, int n) {
    long long s = 0;
    for (int i = 0; i < n; i++) s += (long long)a[i].id * 31 + a[i].priority * 7 + a[i].duration;
    return s;
}

static int sortedByKey(const Record *a, int n, int key) {
    for (int i = 1; i < n; i++) {
        if (key == SORT_BY_ID && a[i - 1].id > a[i].id) return 0;
        if (key == SORT_BY_PRIORITY) {
            if (a[i - 1].priority < a[i].priority) return 0;
            if (a[i - 1].priority == a[i].priority && a[i - 1].daysLeft > a[i].daysLeft) return 0;
        }
        if (key == SORT_BY_DENSITY && getDensity(a[i - 1]) < getDensity(a[i])) return 0;
    }
    return 1;
}

int main(void) {
    const int sizes[] = {0, 1, 2, 3, 5, 24, 100, 101, 1000};   /* includes n > MAX_RECORDS */

    /* every algorithm x size x input shape x key */
    for (int alg = 0; alg < 6; alg++) {
        for (size_t si = 0; si < sizeof(sizes) / sizeof(sizes[0]); si++) {
            for (int mode = 0; mode < 4; mode++) {
                for (int key = 0; key < 3; key++) {
                    int n = sizes[si];
                    Record *a = makeData(n, mode);
                    long long before = checksum(a, n);
                    CmpCtx st = {0, 0};
                    ALGS[alg](a, n, key, &st);
                    if (!sortedByKey(a, n, key) || checksum(a, n) != before) {
                        printf("FAIL: %s n=%d mode=%d key=%d\n", NAMES[alg], n, mode, key);
                        assert(0);
                    }
                    if (n > 1) assert(st.comparisons > 0);
                    free(a);
                }
            }
        }
    }

    /* instrumentation sanity: insertion sort on sorted input does exactly n-1 comparisons */
    {
        Record *a = makeData(50, 1);
        CmpCtx st = {0, 0};
        insertionSort(a, 50, SORT_BY_ID, &st);
        assert(st.comparisons == 49 && st.swaps == 0);
        free(a);
    }

    /* recursive and iterative merge sort are both stable, so they must agree exactly
       even when many records tie on the key (priority has only 5 values) */
    {
        Record *a = makeData(777, 0);
        Record *b = (Record *)malloc(777 * sizeof(Record));
        assert(b != NULL);
        for (int i = 0; i < 777; i++) a[i].id = i;      /* unique IDs identify the order */
        memcpy(b, a, 777 * sizeof(Record));
        CmpCtx s1 = {0, 0}, s2 = {0, 0};
        mergeSort(a, 0, 776, SORT_BY_PRIORITY, &s1);
        mergeSortIterative(b, 777, SORT_BY_PRIORITY, &s2);
        for (int i = 0; i < 777; i++) assert(a[i].id == b[i].id);
        free(a); free(b);
    }

    /* mergeSort on a sub-range must not touch elements outside it */
    {
        Record *a = makeData(30, 0);
        Record *copy = (Record *)malloc(30 * sizeof(Record));
        memcpy(copy, a, 30 * sizeof(Record));
        CmpCtx st = {0, 0};
        mergeSort(a, 5, 20, SORT_BY_ID, &st);
        for (int i = 0; i < 5; i++)   assert(a[i].id == copy[i].id);
        for (int i = 21; i < 30; i++) assert(a[i].id == copy[i].id);
        for (int i = 6; i <= 20; i++) assert(a[i - 1].id <= a[i].id);
        free(a); free(copy);
    }

    /* worst case for last-element pivot: must still finish (stack depth is bounded) */
    {
        int n = 10000;
        Record *a = makeData(n, 1);
        CmpCtx st = {0, 0};
        quickSort(a, 0, n - 1, SORT_BY_ID, &st);
        assert(isSortedById(a, n));
        assert(st.comparisons == (long)n * (n - 1) / 2);   /* exactly n(n-1)/2: Theta(n^2) */

        Record *b = makeData(n, 1);
        CmpCtx st2 = {0, 0};
        quickSortMedian3(b, 0, n - 1, SORT_BY_ID, &st2);
        assert(isSortedById(b, n));
        assert(st2.comparisons < 20L * n);                  /* about n log n, nowhere near n^2 */
        free(a); free(b);
    }

    printf("test_sort: all tests passed\n");
    return 0;
}
