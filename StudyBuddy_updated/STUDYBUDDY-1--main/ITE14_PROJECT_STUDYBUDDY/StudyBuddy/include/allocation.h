#ifndef ALLOCATION_H
#define ALLOCATION_H

#include "record.h"

/* Constrained subproblem: choose WHOLE sessions that fit in capMinutes so the
   total value is maximal (a 0/1 knapsack). value(session) = density * hours,
   where density = priority*10 / (1 + daysLeft). Durations must be >= 1 minute. */

/* The recursive Divide-and-Conquer needs about 2^n calls, so callers should not
   use it above this many sessions (the DP gives the same answer instantly). */
#define DC_MAX_N 25

double getDensity(Record r);       /* value per hour */
double sessionValue(Record r);     /* density * duration / 60 */

/* Greedy: sort by value density (best value per minute first), take what fits.
   Theta(n log n). Not always optimal for 0/1 items. Prints the plan. */
double greedyAllocate(Record arr[], int n, int capMinutes, long *comps);

/* Same greedy, silent. `order` is SORT_BY_DENSITY (ratio greedy) or
   SORT_BY_PRIORITY (the naive "most important first" rule). */
double greedyValue(Record arr[], int n, int capMinutes, int order, long *comps);

/* Divide-and-Conquer: split into "take session i" / "skip session i" and recurse.
   Always optimal, but T(n) = 2T(n-1) + O(1) = O(2^n). Call with index = n - 1. */
double dcAllocate(Record arr[], int index, int capMinutes, long *calls);

/* Dynamic programming baseline for comparison: optimal in O(n * capMinutes). */
double dpAllocate(Record arr[], int n, int capMinutes, long *ops);

#endif
