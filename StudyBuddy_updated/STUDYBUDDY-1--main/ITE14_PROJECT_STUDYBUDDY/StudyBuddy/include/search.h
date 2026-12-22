#ifndef SEARCH_H
#define SEARCH_H

#include "record.h"

typedef enum {
    STRATEGY_LINEAR,            /* scan the array                              */
    STRATEGY_BINARY,            /* array is sorted by ID: binary search        */
    STRATEGY_SORT_THEN_BINARY   /* unsorted, but enough lookups to pay for a sort */
} SearchStrategy;

int  linearSearch(Record arr[], int n, int targetId, CmpCtx *st);
int  binarySearch(Record arr[], int n, int targetId, CmpCtx *st);           /* iterative */
int  binarySearchRecursive(Record arr[], int low, int high, int targetId, CmpCtx *st);

/* Pure decision function (no printing, no searching).
   expectedSearches = how many lookups will be made on this data before it changes.
   Cost model (comparisons):
     linear           ~ expectedSearches * n/2            (average, hit)
     binary           ~ expectedSearches * log2(n + 1)    (needs sorted data)
     sort then binary ~ n*log2(n) + expectedSearches * log2(n + 1)             */
SearchStrategy chooseSearchStrategy(Record arr[], int n, int expectedSearches);
const char    *strategyName(SearchStrategy s);

/* Explains the decision for one lookup, then performs it. */
void decideSearchStrategy(
    Record arr[],
    int n,
    int targetId,
    int expectedSearches
);
#endif
