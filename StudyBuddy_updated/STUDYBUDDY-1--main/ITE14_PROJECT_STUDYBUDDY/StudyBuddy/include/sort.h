#ifndef SORT_H
#define SORT_H

#include "record.h"

/* Sort keys (the `byPriority` argument of every sort selects one of these) */
#define SORT_BY_ID       0   /* ascending ID                                  */
#define SORT_BY_PRIORITY 1   /* higher priority first, then closer deadline   */
#define SORT_BY_DENSITY  2   /* higher value density first (used by Greedy)   */

void insertionSort(Record arr[], int n, int byPriority, CmpCtx *st);

/* Merge sort: recursive (top-down) and iterative (bottom-up) variants.
   Both use one heap buffer of n records, so n is not limited by MAX_RECORDS. */
void mergeSort(Record arr[], int left, int right, int byPriority, CmpCtx *st);
void mergeSortIterative(Record arr[], int n, int byPriority, CmpCtx *st);

void heapSort(Record arr[], int n, int byPriority, CmpCtx *st);

/* Quick sort: last-element pivot (worst case O(n^2) on sorted input) and a
   median-of-three variant that avoids that worst case. Recursion depth is
   O(log n) for both, because the smaller side is always recursed into. */
void quickSort(Record arr[], int low, int high, int byPriority, CmpCtx *st);
void quickSortMedian3(Record arr[], int low, int high, int byPriority, CmpCtx *st);

int  isSortedById(Record arr[], int n);

#endif
