#include "engine.h"

/* ------------------------------------------------------------------ */
/* Deterministic pseudo-random numbers: the same data on every machine */
/* ------------------------------------------------------------------ */
static unsigned long long g_seed = 1;

static void seedRng(unsigned long long s) { g_seed = s; }

static unsigned nextRand(void) {
    g_seed = g_seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned)(g_seed >> 33);
}

static void fillRecord(Record *r, int id) {
    r->id = id;
    strcpy(r->subject, "Generated");
    strcpy(r->topic, "Generated");
    r->priority = 1 + (int)(nextRand() % 5);
    r->daysLeft = (int)(nextRand() % 15);
    r->duration = 15 + (int)(nextRand() % 106);   /* 15..120 minutes */
}

static double absd(double x) { return x < 0 ? -x : x; }

/* ================================================================== */
/*                          SORTING                                    */
/* ================================================================== */

typedef void (*SortFn)(Record *, int, CmpCtx *);

static void sInsertion(Record *a, int n, CmpCtx *s) { insertionSort(a, n, SORT_BY_ID, s); }
static void sMergeRec(Record *a, int n, CmpCtx *s)   { mergeSort(a, 0, n - 1, SORT_BY_ID, s); }
static void sMergeIter(Record *a, int n, CmpCtx *s)  { mergeSortIterative(a, n, SORT_BY_ID, s); }
static void sHeap(Record *a, int n, CmpCtx *s)       { heapSort(a, n, SORT_BY_ID, s); }
static void sQuick(Record *a, int n, CmpCtx *s)      { quickSort(a, 0, n - 1, SORT_BY_ID, s); }
static void sQuickM3(Record *a, int n, CmpCtx *s)    { quickSortMedian3(a, 0, n - 1, SORT_BY_ID, s); }

#define NUM_SORTS 6
static const struct { const char *name; SortFn fn; } SORTS[NUM_SORTS] = {
    {"Insertion",    sInsertion},
    {"Merge (rec)",  sMergeRec},
    {"Merge (iter)", sMergeIter},
    {"Heap",         sHeap},
    {"Quick (last)", sQuick},
    {"Quick (med3)", sQuickM3}
};

typedef struct {
    CmpCtx  st;     /* comparisons and moves from one run */
    double ms;     /* average milliseconds per run, copy cost subtracted */
    int    ok;     /* output verified sorted by ID */
} SortResult;

/* clock() is coarse, so small inputs are sorted many times and averaged. */
static int repsFor(int n) {
    if (n < 1) n = 1;
    return n >= 2000 ? 1 : (20000 / n > 0 ? 20000 / n : 1);
}

static SortResult measureSort(SortFn fn, const Record *src, int n) {
    SortResult res;
    res.st.comparisons = 0; res.st.swaps = 0; res.ms = 0.0; res.ok = 0;
    if (n < 1) { res.ok = 1; return res; }

    Record *work = (Record *)malloc((size_t)n * sizeof(Record));
    if (work == NULL) return res;
    int reps = repsFor(n);

    clock_t t0 = clock();
    for (int r = 0; r < reps; r++) memcpy(work, src, (size_t)n * sizeof(Record));
    double copyTicks = (double)(clock() - t0);

    t0 = clock();
    for (int r = 0; r < reps; r++) {
        CmpCtx s = {0, 0};
        memcpy(work, src, (size_t)n * sizeof(Record));
        fn(work, n, &s);
        res.st = s;
    }
    double ticks = (double)(clock() - t0) - copyTicks;
    if (ticks < 0) ticks = 0;
    res.ms = 1000.0 * ticks / CLOCKS_PER_SEC / reps;
    res.ok = isSortedById(work, n);
    free(work);
    return res;
}

/* Quick demo on the loaded data (small n, so the repetition above matters). */
void runSortBenchmark(Record arr[], int n) {
    if (n == 0) { printf("Load data first!\n"); return; }

    printf("\n=== SORTING PERFORMANCE COMPARISON (n = %d, sorting by ID) ===\n", n);
    printf("  %-13s | %-12s | %-10s | %-10s | %s\n",
           "Algorithm", "Comparisons", "Moves", "Time (ms)", "Sorted?");
    printf("  -----------------------------------------------------------------\n");
    for (int a = 0; a < NUM_SORTS; a++) {
        SortResult r = measureSort(SORTS[a].fn, arr, n);
        printf("  %-13s | %-12ld | %-10ld | %-10.4f | %s\n", SORTS[a].name,
               r.st.comparisons, r.st.swaps, r.ms, r.ok ? "yes" : "NO");
    }
    printf("  (Time = average of many runs; Moves = swaps, shifts or merge copies.)\n");
}

enum { PAT_RANDOM, PAT_SORTED, PAT_REVERSED, PAT_COUNT };
static const char *PAT_NAMES[PAT_COUNT] = {"RANDOM", "ALREADY SORTED", "REVERSE SORTED"};

static Record *makeRecords(int n, int pattern) {
    Record *a = (Record *)malloc((size_t)n * sizeof(Record));
    if (a == NULL) return NULL;
    seedRng(12345ULL + (unsigned long long)n);
    for (int i = 0; i < n; i++) {
        int id = (pattern == PAT_RANDOM)  ? (int)(nextRand() % (unsigned)(n * 10))
               : (pattern == PAT_SORTED)  ? i
                                          : n - i;
        fillRecord(&a[i], id);
    }
    return a;
}

void runSortScalingBenchmark(void) {
    enum { NSIZES = 5 };
    const int sizes[NSIZES] = {500, 1000, 2000, 4000, 8000};
    int failures = 0;

    printf("\n=== SORTING SCALING EXPERIMENT (key = ID, record = %d bytes) ===\n", (int)sizeof(Record));
    printf("Same data for every algorithm; random IDs may repeat.\n");

    for (int pat = 0; pat < PAT_COUNT; pat++) {
        static SortResult res[NSIZES][NUM_SORTS];
        for (int si = 0; si < NSIZES; si++) {
            Record *src = makeRecords(sizes[si], pat);
            if (src == NULL) { printf("Out of memory.\n"); return; }
            for (int a = 0; a < NUM_SORTS; a++) {
                res[si][a] = measureSort(SORTS[a].fn, src, sizes[si]);
                if (!res[si][a].ok) failures++;
            }
            free(src);
        }

        printf("\n--- Input: %s ---\n", PAT_NAMES[pat]);

        printf("Time (ms per sort)\n  %-6s", "n");
        for (int a = 0; a < NUM_SORTS; a++) printf(" | %-12s", SORTS[a].name);
        printf("\n");
        for (int si = 0; si < NSIZES; si++) {
            printf("  %-6d", sizes[si]);
            for (int a = 0; a < NUM_SORTS; a++) printf(" | %-12.3f", res[si][a].ms);
            printf("\n");
        }

        printf("Comparisons\n  %-6s", "n");
        for (int a = 0; a < NUM_SORTS; a++) printf(" | %-12s", SORTS[a].name);
        printf("\n");
        for (int si = 0; si < NSIZES; si++) {
            printf("  %-6d", sizes[si]);
            for (int a = 0; a < NUM_SORTS; a++) printf(" | %-12ld", res[si][a].st.comparisons);
            printf("\n");
        }

        printf("Comparison growth when n doubles (about 4.0 means n^2, about 2.1 means n log n, 2.0 means n)\n  %-6s", "n");
        for (int a = 0; a < NUM_SORTS; a++) printf(" | %-12s", SORTS[a].name);
        printf("\n");
        for (int si = 1; si < NSIZES; si++) {
            if (sizes[si] != 2 * sizes[si - 1]) continue;
            printf("  %-6d", sizes[si]);
            for (int a = 0; a < NUM_SORTS; a++) {
                long prev = res[si - 1][a].st.comparisons;
                if (prev > 0) printf(" | x%-11.2f", (double)res[si][a].st.comparisons / prev);
                else          printf(" | %-12s", "n/a");
            }
            printf("\n");
        }
    }

    printf("\nVerification: %s\n", failures == 0 ? "every output was correctly sorted."
                                                  : "SOME OUTPUTS WERE NOT SORTED (bug!)");
    printf("Reading the tables:\n");
    printf("  Insertion: Theta(n^2) on random and reversed input, Omega(n) when already sorted.\n");
    printf("  Merge and Heap: Theta(n log n) on every input. Merge recursive and iterative\n");
    printf("    do almost the same work; the iterative one just avoids the O(log n) call stack.\n");
    printf("  Quick (last pivot): O(n log n) on random input but Theta(n^2) on sorted or reversed\n");
    printf("    input. Median-of-three removes that worst case for these inputs.\n");
}

/* ================================================================== */
/*                          SEARCHING                                  */
/* ================================================================== */

static Record    *g_arr = NULL;
static int        g_n = 0;
static HashTable *g_ht = NULL;
static volatile int g_sink = 0;

typedef int (*LookupFn)(int id, long *cmp);

static int lkLinear(int id, long *cmp) {
    CmpCtx s = {0, 0};
    int r = linearSearch(g_arr, g_n, id, &s);
    *cmp = s.comparisons;
    return r;
}
static int lkBinary(int id, long *cmp) {
    CmpCtx s = {0, 0};
    int r = binarySearch(g_arr, g_n, id, &s);
    *cmp = s.comparisons;
    return r;
}
static int lkBinaryRec(int id, long *cmp) {
    CmpCtx s = {0, 0};
    int r = binarySearchRecursive(g_arr, 0, g_n - 1, id, &s);
    *cmp = s.comparisons;
    return r;
}
static int lkHash(int id, long *cmp) {
    int probes = 0;
    Record *r = hashSearch(g_ht, id, &probes);
    *cmp = probes;
    return r ? 1 : -1;
}

/* Average comparisons from one pass; time from repeated passes (at least ~20 ms). */
static void runLookups(LookupFn f, const int *ids, int k, double *avgCmp,
                       double *usPerLookup, int *found) {
    long total = 0;
    *found = 0;
    for (int i = 0; i < k; i++) {
        long c = 0;
        if (f(ids[i], &c) >= 0) (*found)++;
        total += c;
    }
    *avgCmp = (double)total / k;

    long rounds = 0;
    clock_t t0 = clock();
    do {
        for (int i = 0; i < k; i++) { long c; g_sink += f(ids[i], &c); }
        rounds++;
    } while ((clock() - t0) < CLOCKS_PER_SEC / 50 && rounds < 20000);
    double sec = (double)(clock() - t0) / CLOCKS_PER_SEC;
    *usPerLookup = 1e6 * sec / ((double)rounds * k);
}

void runSearchScalingBenchmark(void) {
    enum { NSIZES = 3, K = 2000 };
    const int sizes[NSIZES] = {1000, 10000, 100000};
    static int ids[K];

    printf("\n=== SEARCH SCALING EXPERIMENT (%d lookups per size: half hits, half misses) ===\n", K);
    printf("Array is sorted by ID (IDs are 1, 4, 7, ...); hash table has one bucket per record.\n");

    for (int si = 0; si < NSIZES; si++) {
        int n = sizes[si];
        g_n = n;
        g_arr = (Record *)malloc((size_t)n * sizeof(Record));
        if (g_arr == NULL) { printf("Out of memory.\n"); return; }
        seedRng(777);
        for (int i = 0; i < n; i++) fillRecord(&g_arr[i], 3 * i + 1);

        clock_t t0 = clock();
        g_ht = createHashTable(n);
        for (int i = 0; i < n; i++) hashInsert(g_ht, g_arr[i]);
        double buildMs = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;

        for (int i = 0; i < K; i++) {
            int j = (int)(nextRand() % (unsigned)n);
            ids[i] = (i % 2 == 0) ? g_arr[j].id : 3 * j + 2;   /* hit : guaranteed miss */
        }

        printf("\nn = %d   (hash build: %.2f ms, load factor %.2f)\n", n, buildMs, hashLoadFactor(g_ht));
        printf("  %-18s | %-20s | %-12s | %s\n", "Method", "Avg comparisons", "us / lookup", "Hits found");
        printf("  -------------------------------------------------------------------------\n");

        const struct { const char *name; LookupFn fn; } methods[4] = {
            {"Linear",            lkLinear},
            {"Binary (iter)",     lkBinary},
            {"Binary (recursive)", lkBinaryRec},
            {"Hash (chaining)",   lkHash}
        };
        for (int m = 0; m < 4; m++) {
            double avg, us; int found;
            runLookups(methods[m].fn, ids, K, &avg, &us, &found);
            printf("  %-18s | %-20.2f | %-12.4f | %d/%d%s\n", methods[m].name, avg, us,
                   found, K / 2, found == K / 2 ? "" : "  <-- WRONG");
        }

        /* Where the decision function switches from "linear" to "sort first" */
        int breakEven = 0;
        if (n >= 2) {
            Record t = g_arr[0]; g_arr[0] = g_arr[1]; g_arr[1] = t;   /* make it unsorted */
            for (int k = 1; k <= n; k++)
                if (chooseSearchStrategy(g_arr, n, k) == STRATEGY_SORT_THEN_BINARY) { breakEven = k; break; }
            t = g_arr[0]; g_arr[0] = g_arr[1]; g_arr[1] = t;
        }
        printf("  Unsorted data: sorting first pays off from about %d lookups (cost model).\n", breakEven);

        freeHashTable(g_ht); g_ht = NULL;
        free(g_arr); g_arr = NULL;
    }
    printf("\nExpected: linear ~ 0.75n comparisons for this mix; binary <= floor(log2 n)+1;\n");
    printf("hash ~ 1 + a/2 on hits and ~ a on misses (a = load factor). Iterative and recursive\n");
    printf("binary search make identical comparisons; recursion only costs O(log n) stack frames.\n");
}

/* ================================================================== */
/*                          HASHING                                    */
/* ================================================================== */

static double avgProbes(HashTable *ht, const int *keys, int nkeys) {
    long total = 0;
    for (int i = 0; i < nkeys; i++) {
        int p = 0;
        hashSearch(ht, keys[i], &p);
        total += p;
    }
    return nkeys > 0 ? (double)total / nkeys : 0.0;
}

static HashTable *tableFromKeys(int size, const int *keys, int nkeys) {
    HashTable *ht = createHashTable(size);
    if (ht == NULL) return NULL;
    Record r;
    for (int i = 0; i < nkeys; i++) { fillRecord(&r, keys[i]); hashInsert(ht, r); }
    return ht;
}

void runHashExperiment(void) {
    enum { N = 2000, MISSES = 2000 };
    static int keys[N], absent[MISSES];

    printf("\n=== HASH TABLE EXPERIMENT (separate chaining, h(k) = k mod buckets) ===\n");

    /* N distinct random keys, deduplicated with a scratch table */
    seedRng(2024);
    HashTable *scratch = createHashTable(4001);
    int cnt = 0;
    Record tmp;
    while (cnt < N) {
        int k = (int)(nextRand() % 10000000u);
        fillRecord(&tmp, k);
        if (hashInsert(scratch, tmp)) keys[cnt++] = k;
    }
    freeHashTable(scratch);
    for (int i = 0; i < MISSES; i++) absent[i] = 10000000 + i;   /* never inserted */

    /* A. load factor sweep */
    printf("\nA) Load factor sweep (%d random keys; measured vs theory)\n", N);
    printf("  %-6s | %-8s | %-10s | %-9s | %-8s | %-10s | %-8s | %-10s | %s\n",
           "a", "Buckets", "Collisions", "Max chain", "Empty %", "Hit probes", "Theory", "Miss probes", "Theory");
    const double loads[] = {0.25, 0.5, 0.75, 1.0, 2.0, 4.0, 8.0};
    for (size_t i = 0; i < sizeof(loads) / sizeof(loads[0]); i++) {
        int size = (int)(N / loads[i] + 0.5);
        HashTable *ht = tableFromKeys(size, keys, N);
        if (ht == NULL) { printf("Out of memory.\n"); return; }
        double a = hashLoadFactor(ht);
        printf("  %-6.2f | %-8d | %-10ld | %-9d | %-8.1f | %-10.2f | %-8.2f | %-10.2f | %.2f\n",
               a, hashSize(ht), hashCollisions(ht), hashMaxChain(ht),
               100.0 * hashEmptyBuckets(ht) / hashSize(ht),
               avgProbes(ht, keys, N), 1.0 + a / 2.0,
               avgProbes(ht, absent, MISSES), a);
        freeHashTable(ht);
    }
    printf("  Average cost stays O(1) while a is a constant, and grows linearly with a.\n");
    printf("  The worst case (every key in one bucket) is O(n) per operation.\n");

    /* B. key pattern vs table size */
    printf("\nB) Key pattern vs table size (1000 keys, load factor about 1)\n");
    printf("  %-28s | %-8s | %-13s | %-9s | %s\n", "Keys", "Buckets", "Empty buckets", "Max chain", "Hit probes");
    static int stride[1000], seq[1000];
    for (int i = 0; i < 1000; i++) { stride[i] = 100 * i; seq[i] = i; }
    const struct { const char *name; const int *k; int size; } cases[3] = {
        {"multiples of 100",            stride, 1000},
        {"multiples of 100 (prime)",    stride, 1009},
        {"sequential 0..999",           seq,    1000}
    };
    for (int c = 0; c < 3; c++) {
        HashTable *ht = tableFromKeys(cases[c].size, cases[c].k, 1000);
        if (ht == NULL) { printf("Out of memory.\n"); return; }
        printf("  %-28s | %-8d | %-13d | %-9d | %.2f\n", cases[c].name, hashSize(ht),
               hashEmptyBuckets(ht), hashMaxChain(ht), avgProbes(ht, cases[c].k, 1000));
        freeHashTable(ht);
    }
    printf("  Keys that share a factor with the bucket count pile into few buckets;\n");
    printf("  a prime bucket count spreads them out.\n");

    /* C. rehash */
    printf("\nC) Rehash: %d keys in a table that is too small\n", N);
    HashTable *ht = tableFromKeys(101, keys, N);
    if (ht == NULL) { printf("Out of memory.\n"); return; }
    printf("  %-24s | %-8s | %-5s | %-9s | %s\n", "State", "Buckets", "a", "Max chain", "Hit probes");
    printf("  %-24s | %-8d | %-5.2f | %-9d | %.2f\n", "before rehash", hashSize(ht),
           hashLoadFactor(ht), hashMaxChain(ht), avgProbes(ht, keys, N));
    if (hashRehash(ht, 2003))
        printf("  %-24s | %-8d | %-5.2f | %-9d | %.2f\n", "after rehash to 2003", hashSize(ht),
               hashLoadFactor(ht), hashMaxChain(ht), avgProbes(ht, keys, N));
    freeHashTable(ht);
}

/* ================================================================== */
/*                  GREEDY vs DIVIDE-AND-CONQUER vs DP                 */
/* ================================================================== */

static Record *makeInstance(int n, unsigned long long seed) {
    Record *a = (Record *)malloc((size_t)n * sizeof(Record));
    if (a == NULL) return NULL;
    seedRng(seed);
    for (int i = 0; i < n; i++) fillRecord(&a[i], i);
    return a;
}

static double gapPct(double opt, double v) { return opt > 0 ? 100.0 * (opt - v) / opt : 0.0; }

void runAllocationExperiment(Record data[], int n) {
    printf("\n=== STUDY-TIME ALLOCATION: GREEDY vs DIVIDE-AND-CONQUER vs DP ===\n");
    printf("Value of a session = (priority*10 / (1+daysLeft)) * hours. Whole sessions only.\n");

    /* A. the real data set */
    printf("\nA) Your %d sessions with different time budgets\n", n);
    if (n > 0) {
        printf("  %-7s | %-12s | %-12s | %-9s | %-10s | %-10s | %-12s | %s\n", "Minutes", "Greedy(prio)",
               "Greedy(dens)", "Optimal", "Gap prio %", "Gap dens %", "D&C calls", "D&C = optimal?");
        int subP = 0, subD = 0, rows = 0;
        for (int cap = 60; cap <= 600; cap += 60) {
            long c1, c2, ops, calls = 0;
            double gp  = greedyValue(data, n, cap, SORT_BY_PRIORITY, &c1);
            double gd  = greedyValue(data, n, cap, SORT_BY_DENSITY, &c2);
            double opt = dpAllocate(data, n, cap, &ops);
            rows++;
            if (opt - gp > 1e-9) subP++;
            if (opt - gd > 1e-9) subD++;
            if (n <= DC_MAX_N) {
                double dc = dcAllocate(data, n - 1, cap, &calls);
                printf("  %-7d | %-12.2f | %-12.2f | %-9.2f | %-10.1f | %-10.1f | %-12ld | %s\n", cap, gp, gd, opt,
                       gapPct(opt, gp), gapPct(opt, gd), calls, absd(dc - opt) < 1e-9 ? "yes" : "NO (bug)");
            } else {
                printf("  %-7d | %-12.2f | %-12.2f | %-9.2f | %-10.1f | %-10.1f | %-12s | %s\n", cap, gp, gd, opt,
                       gapPct(opt, gp), gapPct(opt, gd), "skipped", "n > DC_MAX_N");
            }
        }
        printf("  Not optimal: Greedy(prio) %d of %d budgets, Greedy(dens) %d of %d budgets.\n", subP, rows, subD, rows);
    }

    /* B. many random instances */
    enum { TRIALS = 500, TN = 12 };
    int subP = 0, subD = 0, dcBad = 0;
    double sumP = 0, sumD = 0, maxP = 0, maxD = 0;
    for (int t = 0; t < TRIALS; t++) {
        Record *inst = makeInstance(TN, 1000ULL + (unsigned long long)t);
        if (inst == NULL) return;
        int cap = 100 + (int)(nextRand() % 401);
        long c, ops, calls = 0;
        double opt = dpAllocate(inst, TN, cap, &ops);
        double gp = greedyValue(inst, TN, cap, SORT_BY_PRIORITY, &c);
        double gd = greedyValue(inst, TN, cap, SORT_BY_DENSITY, &c);
        double dc = dcAllocate(inst, TN - 1, cap, &calls);
        if (absd(dc - opt) > 1e-9) dcBad++;
        double eP = gapPct(opt, gp), eD = gapPct(opt, gd);
        if (eP > 1e-9) { subP++; sumP += eP; if (eP > maxP) maxP = eP; }
        if (eD > 1e-9) { subD++; sumD += eD; if (eD > maxD) maxD = eD; }
        free(inst);
    }
    printf("\nB) %d random instances (%d sessions each, budget 100-500 min)\n", TRIALS, TN);
    printf("  %-18s | %-20s | %-22s | %s\n", "Strategy", "Suboptimal (of 500)", "Avg gap when worse %", "Worst gap %");
    printf("  %-18s | %-20d | %-22.1f | %.1f\n", "Greedy (priority)", subP, subP ? sumP / subP : 0.0, maxP);
    printf("  %-18s | %-20d | %-22.1f | %.1f\n", "Greedy (density)", subD, subD ? sumD / subD : 0.0, maxD);
    printf("  Divide-and-Conquer matched the optimum in %d of %d instances (it is exact).\n", TRIALS - dcBad, TRIALS);

    /* C. cost of exactness */
    printf("\nC) Cost of being exact (budget 600 min)\n");
    printf("  %-5s | %-14s | %-10s | %-12s | %s\n", "n", "D&C calls", "D&C ms", "DP operations", "DP ms");
    const int ns[] = {10, 15, 20, 25, 100, 1000};
    for (size_t i = 0; i < sizeof(ns) / sizeof(ns[0]); i++) {
        int m = ns[i];
        Record *inst = makeInstance(m, 4242);
        if (inst == NULL) return;
        long calls = 0, ops = 0;
        double dcMs = -1.0;
        if (m <= DC_MAX_N) {
            clock_t t0 = clock();
            dcAllocate(inst, m - 1, 600, &calls);
            dcMs = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;
        }
        clock_t t1 = clock();
        dpAllocate(inst, m, 600, &ops);
        double dpMs = 1000.0 * (double)(clock() - t1) / CLOCKS_PER_SEC;
        if (m <= DC_MAX_N) printf("  %-5d | %-14ld | %-10.2f | %-12ld | %.3f\n", m, calls, dcMs, ops, dpMs);
        else               printf("  %-5d | %-14s | %-10s | %-12ld | %.3f\n", m, "not run", "-", ops, dpMs);
        free(inst);
    }
    printf("  D&C calls grow by about 2x per extra session (O(2^n)); DP is O(n * budget).\n");
    printf("  Greedy is Theta(n log n) (the sort) but only exact when no better combination exists.\n");
}

void runAllExperiments(Record data[], int n) {
    runSortScalingBenchmark();
    runSearchScalingBenchmark();
    runHashExperiment();
    runAllocationExperiment(data, n);
}
