#include "engine.h"

/* Value density = value per hour = priority / urgency */
double getDensity(Record r) {
    return (r.priority * 10.0) / (1.0 + r.daysLeft);
}

double sessionValue(Record r) {
    return getDensity(r) * (r.duration / 60.0);
}

/* ========================================================= */
/* GREEDY vs DIVIDE-AND-CONQUER (Study-Time Allocation)      */
/* Constrained Subproblem: You have 'capMinutes' of free     */
/* time. Pick whole sessions to maximize total study value.  */
/* ========================================================= */

/* 1. Greedy Strategy: sort by value density, then take whatever still fits.
   verbose = 1 prints the chosen plan. */
static double greedyCore(Record arr[], int n, int capMinutes, int order,
                         long *comps, int verbose) {
    *comps = 0;
    if (n <= 0 || capMinutes <= 0) return 0.0;

    Record *temp = (Record *)malloc((size_t)n * sizeof(Record));
    if (temp == NULL) return 0.0;
    memcpy(temp, arr, (size_t)n * sizeof(Record));

    CmpCtx st = {0, 0};
    mergeSort(temp, 0, n - 1, order, &st);
    *comps = st.comparisons;

    int timeLeft = capMinutes;
    double totalValue = 0.0;
    if (verbose) printf("\n  [Greedy Plan (Whole Sessions, Best Value per Minute First)]:\n");
    for (int i = 0; i < n; i++) {
        if (temp[i].duration <= timeLeft) {
            double val = sessionValue(temp[i]);
            totalValue += val;
            timeLeft -= temp[i].duration;
            if (verbose)
                printf("    -> Take ID %d (%s - %s): %d mins | Value: %.2f\n",
                       temp[i].id, temp[i].subject, temp[i].topic, temp[i].duration, val);
        }
    }
    free(temp);
    return totalValue;
}

double greedyAllocate(Record arr[], int n, int capMinutes, long *comps) {
    return greedyCore(arr, n, capMinutes, SORT_BY_DENSITY, comps, 1);
}

double greedyValue(Record arr[], int n, int capMinutes, int order, long *comps) {
    return greedyCore(arr, n, capMinutes, order, comps, 0);
}

/* 2. Divide-and-Conquer (0/1 Knapsack Recursion): explores include vs exclude */
double dcAllocate(Record arr[], int index, int capMinutes, long *calls) {
    (*calls)++;
    if (index < 0 || capMinutes <= 0) return 0.0;

    /* If current session doesn't fit, skip it */
    if (arr[index].duration > capMinutes) {
        return dcAllocate(arr, index - 1, capMinutes, calls);
    }

    /* Divide into 2 subproblems: INCLUDE session vs EXCLUDE session */
    double include = sessionValue(arr[index]) +
                     dcAllocate(arr, index - 1, capMinutes - arr[index].duration, calls);
    double exclude = dcAllocate(arr, index - 1, capMinutes, calls);

    return (include > exclude) ? include : exclude;
}

/* 3. Dynamic programming baseline: best[w] = best value using at most w minutes.
   Theta(n * capMinutes) time, Theta(capMinutes) space. */
double dpAllocate(Record arr[], int n, int capMinutes, long *ops) {
    *ops = 0;
    if (n <= 0 || capMinutes <= 0) return 0.0;

    double *best = (double *)calloc((size_t)capMinutes + 1, sizeof(double));
    if (best == NULL) return 0.0;

    for (int i = 0; i < n; i++) {
        int d = arr[i].duration;
        double v = sessionValue(arr[i]);
        for (int w = capMinutes; w >= d; w--) {
            (*ops)++;
            if (best[w - d] + v > best[w]) best[w] = best[w - d] + v;
        }
    }
    double result = best[capMinutes];
    free(best);
    return result;
}
