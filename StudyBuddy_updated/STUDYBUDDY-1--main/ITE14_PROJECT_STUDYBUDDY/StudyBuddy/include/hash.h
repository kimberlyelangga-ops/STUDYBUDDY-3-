#ifndef HASH_H
#define HASH_H

#include "record.h"

/* Opaque type: the node layout, bucket array and counters live in hash.c.
   Callers can only use the functions below, so the collision strategy
   (separate chaining today) can change without touching any other module. */
typedef struct HashTable HashTable;

HashTable* createHashTable(int size);                 /* size >= 1 buckets      */
int        hashInsert(HashTable *ht, Record r);       /* 1 = stored, 0 = duplicate ID */
Record*    hashSearch(HashTable *ht, int id, int *probes); /* probes = chain nodes visited */
int        hashDelete(HashTable *ht, int id);         /* 1 = removed, 0 = not found   */
int        hashRehash(HashTable *ht, int newSize);    /* 1 = ok, 0 = failed (table unchanged) */
void       printHashStats(HashTable *ht);
void       freeHashTable(HashTable *ht);

/* Read-only accessors for experiments and reporting */
int    hashCount(const HashTable *ht);        /* stored records                          */
int    hashSize(const HashTable *ht);         /* number of buckets                       */
long   hashCollisions(const HashTable *ht);   /* inserts that landed in a non-empty bucket */
double hashLoadFactor(const HashTable *ht);   /* count / size                            */
int    hashMaxChain(const HashTable *ht);     /* longest chain                           */
int    hashEmptyBuckets(const HashTable *ht);

#endif
