#include <assert.h>
#include "engine.h"

int main(void) {
    /* sorted array with gaps: IDs 2, 5, 8, ... (3*i + 2) */
    enum { N = 200 };
    Record a[N];
    memset(a, 0, sizeof(a));
    for (int i = 0; i < N; i++) a[i].id = 3 * i + 2;

    /* every present ID and many absent IDs: all three searches must agree */
    for (int t = -3; t < 3 * N + 6; t++) {
        CmpCtx s1 = {0, 0}, s2 = {0, 0}, s3 = {0, 0};
        int expected = (t >= 2 && (t - 2) % 3 == 0 && (t - 2) / 3 < N) ? (t - 2) / 3 : -1;
        assert(linearSearch(a, N, t, &s1) == expected);
        assert(binarySearch(a, N, t, &s2) == expected);
        assert(binarySearchRecursive(a, 0, N - 1, t, &s3) == expected);
        assert(s2.comparisons == s3.comparisons);         /* same probes, iterative or recursive */
        assert(s2.comparisons <= 8);                       /* floor(log2 200) + 1 = 8 */
    }

    /* empty and single-element arrays */
    {
        CmpCtx st = {0, 0};
        assert(linearSearch(a, 0, 2, &st) == -1);
        assert(binarySearch(a, 0, 2, &st) == -1);
        assert(binarySearchRecursive(a, 0, -1, 2, &st) == -1);
        assert(binarySearch(a, 1, 2, &st) == 0);
        assert(binarySearch(a, 1, 3, &st) == -1);
    }

    /* the old tiny test: unsorted data must be sorted before binary search works */
    {
        Record u[5] = {{5,"A","a",1,1,10},{3,"B","b",1,1,10},{9,"C","c",1,1,10},{1,"D","d",1,1,10},{7,"E","e",1,1,10}};
        CmpCtx st = {0, 0};
        assert(linearSearch(u, 5, 9, &st) == 2);
        assert(linearSearch(u, 5, 4, &st) == -1);
        mergeSort(u, 0, 4, SORT_BY_ID, &st);
        assert(isSortedById(u, 5));
        assert(binarySearch(u, 5, 7, &st) == 3);
        assert(binarySearch(u, 5, 4, &st) == -1);
    }

    /* decision function */
    {
        Record big[1000];
        memset(big, 0, sizeof(big));
        for (int i = 0; i < 1000; i++) big[i].id = i;
        assert(chooseSearchStrategy(big, 1000, 1) == STRATEGY_BINARY);
        assert(chooseSearchStrategy(big, 3, 1) == STRATEGY_LINEAR);      /* tiny: log2(n+1) is not below n/2 */
        assert(chooseSearchStrategy(big, 1, 50) == STRATEGY_LINEAR);
        assert(chooseSearchStrategy(big, 0, 50) == STRATEGY_LINEAR);

        Record t = big[0]; big[0] = big[1]; big[1] = t;                  /* now unsorted */
        assert(chooseSearchStrategy(big, 1000, 1) == STRATEGY_LINEAR);   /* sorting for one lookup is not worth it */
        assert(chooseSearchStrategy(big, 1000, 1000) == STRATEGY_SORT_THEN_BINARY);
        assert(chooseSearchStrategy(big, 1000, 0) == STRATEGY_LINEAR);   /* nonsense count is treated as 1 */

        assert(strategyName(STRATEGY_LINEAR) != NULL);
        assert(strategyName(STRATEGY_BINARY) != NULL);
        assert(strategyName(STRATEGY_SORT_THEN_BINARY) != NULL);
    }
/* Verify that Sort-Then-Binary actually sorts before searching. */
{
    Record u[5] = {
        {5, "A", "a", 1, 1, 10},
        {3, "B", "b", 1, 1, 10},
        {9, "C", "c", 1, 1, 10},
        {1, "D", "d", 1, 1, 10},
        {7, "E", "e", 1, 1, 10}
    };

    CmpCtx sortStats = {0, 0};
    CmpCtx searchStats = {0, 0};

    assert(!isSortedById(u, 5));

    mergeSort(u, 0, 4, SORT_BY_ID, &sortStats);

    assert(isSortedById(u, 5));
    assert(binarySearch(u, 5, 7, &searchStats) == 3);
    assert(binarySearch(u, 5, 4, &searchStats) == -1);
}
    /* duplicate IDs: linear returns the first match, binary returns any match */
    {
        Record d[5];
        int ids[5] = {1, 3, 3, 3, 5};
        CmpCtx s1 = {0, 0}, s2 = {0, 0}, s3 = {0, 0};
        memset(d, 0, sizeof(d));
        for (int i = 0; i < 5; i++) d[i].id = ids[i];

        assert(linearSearch(d, 5, 3, &s1) == 1);
        int b = binarySearch(d, 5, 3, &s2);
        int r = binarySearchRecursive(d, 0, 4, 3, &s3);
        assert(b >= 1 && b <= 3);
        assert(r >= 1 && r <= 3);
    }

    printf("test_search: all tests passed\n");
    return 0;
}
