#ifndef RECORD_H
#define RECORD_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_RECORDS 100
#define STR_LEN     40

/* Study session record (shared by every module) */
typedef struct {
    int  id;
    char subject[STR_LEN];
    char topic[STR_LEN];
    int  priority;   /* 1 (low) to 5 (high) */
    int  daysLeft;   /* days until exam/deadline */
    int  duration;   /* minutes needed */
} Record;

/* Counters for empirical measurement */
typedef struct {
    long comparisons;
    long swaps;
} CmpCtx;

int  loadRecords(const char *path, Record arr[], int maxRecords); /* returns count */
void printTable(Record arr[], int n);
void clearInput(void);

/* A record is valid when: priority 1..5, daysLeft >= 0, duration >= 1, id >= 0 */
int  isValidRecord(const Record *r);

/* Validated console input. Both re-prompt until the value is acceptable and
   return 1, or return 0 if input ends (EOF). */
int  readInt(const char *prompt, int min, int max, int *out);
int  readText(const char *prompt, char *buf, int size);

#endif
