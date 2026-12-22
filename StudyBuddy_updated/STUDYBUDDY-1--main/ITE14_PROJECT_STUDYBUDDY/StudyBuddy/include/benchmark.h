#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "record.h"

/* Quick demo on the loaded data: all sorts, sorted by ID, comparisons/moves/time. */
void runSortBenchmark(Record arr[], int n);

/* Experiments for the report. All use a fixed seed, so counts are reproducible
   (timings vary with the machine). Each prints tables to stdout. */
void runSortScalingBenchmark(void);                 /* n = 500..8000 x 3 input patterns x 6 sorts */
void runSearchScalingBenchmark(void);               /* linear / binary (iterative, recursive) / hash */
void runHashExperiment(void);                       /* load factor sweep, key patterns, rehash */
void runAllocationExperiment(Record data[], int n); /* Greedy vs D&C vs DP */
void runAllExperiments(Record data[], int n);

#endif
