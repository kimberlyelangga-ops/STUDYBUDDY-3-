#include "engine.h"

/* Separate chaining. Expected probes at load factor a:
   successful search ~ 1 + a/2, unsuccessful search ~ a (+ the bucket check). */
typedef struct HNode {
    Record data;
    struct HNode *next;
} HNode;

struct HashTable {
    HNode **buckets;
    int size;
    int count;
    long collisions;
};

/* Division method. The cast to unsigned avoids abs(INT_MIN) overflow and
   gives negative IDs a valid bucket. */
static int hashFunc(int id, int size) {
    return (int)((unsigned int)id % (unsigned int)size);
}

HashTable* createHashTable(int size) {
    if (size < 1) size = 1;
    HashTable *ht = (HashTable *)malloc(sizeof(HashTable));
    if (ht == NULL) return NULL;
    ht->buckets = (HNode **)calloc((size_t)size, sizeof(HNode *));
    if (ht->buckets == NULL) { free(ht); return NULL; }
    ht->size = size;
    ht->count = 0;
    ht->collisions = 0;
    return ht;
}

int hashInsert(HashTable *ht, Record r) {
    int index = hashFunc(r.id, ht->size);
    HNode *curr = ht->buckets[index];

    /* Check for duplicate ID */
    while (curr != NULL) {
        if (curr->data.id == r.id) return 0;
        curr = curr->next;
    }

    HNode *newNode = (HNode *)malloc(sizeof(HNode));
    if (newNode == NULL) { fprintf(stderr, "hashInsert: out of memory\n"); return 0; }

    if (ht->buckets[index] != NULL) ht->collisions++;
    newNode->data = r;
    newNode->next = ht->buckets[index];
    ht->buckets[index] = newNode;
    ht->count++;
    return 1;
}

Record* hashSearch(HashTable *ht, int id, int *probes) {
    int index = hashFunc(id, ht->size);
    HNode *curr = ht->buckets[index];
    *probes = 0;

    while (curr != NULL) {
        (*probes)++;
        if (curr->data.id == id) return &curr->data;
        curr = curr->next;
    }
    return NULL;
}

int hashDelete(HashTable *ht, int id) {
    int index = hashFunc(id, ht->size);
    HNode *curr = ht->buckets[index];
    HNode *prev = NULL;

    while (curr != NULL) {
        if (curr->data.id == id) {
            if (prev == NULL) ht->buckets[index] = curr->next;
            else              prev->next = curr->next;
            free(curr);
            ht->count--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

/* Moves every node into a table of newSize buckets (no node is copied or freed).
   Collision count is recomputed for the new layout. */
int hashRehash(HashTable *ht, int newSize) {
    if (newSize < 1) return 0;
    HNode **nb = (HNode **)calloc((size_t)newSize, sizeof(HNode *));
    if (nb == NULL) return 0;

    long collisions = 0;
    for (int i = 0; i < ht->size; i++) {
        HNode *p = ht->buckets[i];
        while (p) {
            HNode *next = p->next;
            int idx = hashFunc(p->data.id, newSize);
            if (nb[idx] != NULL) collisions++;
            p->next = nb[idx];
            nb[idx] = p;
            p = next;
        }
    }
    free(ht->buckets);
    ht->buckets = nb;
    ht->size = newSize;
    ht->collisions = collisions;
    return 1;
}

int    hashCount(const HashTable *ht)      { return ht->count; }
int    hashSize(const HashTable *ht)       { return ht->size; }
long   hashCollisions(const HashTable *ht) { return ht->collisions; }
double hashLoadFactor(const HashTable *ht) { return (double)ht->count / ht->size; }

int hashMaxChain(const HashTable *ht) {
    int maxChain = 0;
    for (int i = 0; i < ht->size; i++) {
        int len = 0;
        for (HNode *p = ht->buckets[i]; p != NULL; p = p->next) len++;
        if (len > maxChain) maxChain = len;
    }
    return maxChain;
}

int hashEmptyBuckets(const HashTable *ht) {
    int empty = 0;
    for (int i = 0; i < ht->size; i++)
        if (ht->buckets[i] == NULL) empty++;
    return empty;
}

void printHashStats(HashTable *ht) {
    double loadFactor = hashLoadFactor(ht);
    printf("\n--- Hash Table Stats (Buckets: %d) ---\n", ht->size);
    printf("Stored Records : %d\n", ht->count);
    printf("Load Factor (a): %.2f (Expected avg probes: %.2f)\n", loadFactor, 1.0 + loadFactor / 2.0);
    printf("Collisions     : %ld | Max Chain Length: %d | Empty Buckets: %d\n",
           ht->collisions, hashMaxChain(ht), hashEmptyBuckets(ht));

    /* Printing every bucket is only readable for small tables */
    if (ht->size > 40) { printf("  (bucket listing skipped: more than 40 buckets)\n"); return; }
    for (int i = 0; i < ht->size; i++) {
        printf("  Bucket[%d]: ", i);
        HNode *p = ht->buckets[i];
        if (!p) printf("EMPTY");
        while (p) {
            printf("ID %d%s", p->data.id, p->next ? " -> " : "");
            p = p->next;
        }
        printf("\n");
    }
}

void freeHashTable(HashTable *ht) {
    if (ht == NULL) return;
    for (int i = 0; i < ht->size; i++) {
        HNode *p = ht->buckets[i];
        while (p) {
            HNode *tmp = p;
            p = p->next;
            free(tmp);
        }
    }
    free(ht->buckets);
    free(ht);
}
