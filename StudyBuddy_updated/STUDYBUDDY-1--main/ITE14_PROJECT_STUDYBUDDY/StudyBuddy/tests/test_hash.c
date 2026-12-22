#include <assert.h>
#include "engine.h"

static Record rec(int id) {
    Record r;
    memset(&r, 0, sizeof(r));
    r.id = id; strcpy(r.subject, "S"); strcpy(r.topic, "T");
    r.priority = 3; r.daysLeft = 3; r.duration = 30;
    return r;
}

int main(void) {
    int probes = 0;

    /* basic insert / duplicate / search / delete */
    {
        HashTable *ht = createHashTable(5);
        assert(hashInsert(ht, rec(33)) == 1);
        assert(hashInsert(ht, rec(33)) == 0);          /* duplicate rejected */
        assert(hashCount(ht) == 1);
        Record *f = hashSearch(ht, 33, &probes);
        assert(f != NULL && f->id == 33 && probes == 1);
        assert(hashSearch(ht, 34, &probes) == NULL);
        assert(hashDelete(ht, 33) == 1);
        assert(hashDelete(ht, 33) == 0);
        assert(hashCount(ht) == 0);
        freeHashTable(ht);
    }

    /* everything collides in a 1-bucket table; chain operations at head, middle and tail */
    {
        HashTable *ht = createHashTable(1);
        for (int id = 1; id <= 5; id++) assert(hashInsert(ht, rec(id)));
        assert(hashCount(ht) == 5 && hashSize(ht) == 1);
        assert(hashMaxChain(ht) == 5);
        assert(hashCollisions(ht) == 4);               /* every insert after the first collided */
        assert(hashEmptyBuckets(ht) == 0);
        assert(hashLoadFactor(ht) == 5.0);

        assert(hashSearch(ht, 3, &probes) != NULL);
        assert(probes >= 1 && probes <= 5);
        assert(hashSearch(ht, 99, &probes) == NULL && probes == 5);   /* a miss walks the whole chain */

        assert(hashDelete(ht, 5) == 1);                /* head (newest) */
        assert(hashDelete(ht, 3) == 1);                /* middle */
        assert(hashDelete(ht, 1) == 1);                /* tail (oldest) */
        assert(hashCount(ht) == 2);
        assert(hashSearch(ht, 2, &probes) != NULL);
        assert(hashSearch(ht, 4, &probes) != NULL);
        assert(hashSearch(ht, 3, &probes) == NULL);
        freeHashTable(ht);
    }

    /* invalid sizes are coerced; negative IDs and extreme IDs are handled */
    {
        HashTable *ht = createHashTable(0);
        assert(ht != NULL && hashSize(ht) == 1);
        freeHashTable(ht);

        ht = createHashTable(7);
        assert(hashInsert(ht, rec(-5)));
        assert(hashInsert(ht, rec(-2147483647 - 1)));  /* INT_MIN: abs() would overflow */
        assert(hashInsert(ht, rec(2147483647)));
        assert(hashSearch(ht, -5, &probes) != NULL);
        assert(hashSearch(ht, -2147483647 - 1, &probes) != NULL);
        assert(hashSearch(ht, 2147483647, &probes) != NULL);
        freeHashTable(ht);
    }

    /* many records, then rehash keeps all of them */
    {
        HashTable *ht = createHashTable(11);
        for (int id = 0; id < 5000; id++) assert(hashInsert(ht, rec(id * 7)));
        assert(hashCount(ht) == 5000);
        int before = hashMaxChain(ht);

        assert(hashRehash(ht, 0) == 0);                /* invalid: table unchanged */
        assert(hashSize(ht) == 11 && hashCount(ht) == 5000);

        assert(hashRehash(ht, 5003) == 1);
        assert(hashSize(ht) == 5003 && hashCount(ht) == 5000);
        assert(hashMaxChain(ht) < before);
        for (int id = 0; id < 5000; id++) {
            Record *f = hashSearch(ht, id * 7, &probes);
            assert(f != NULL && f->id == id * 7);
        }
        assert(hashSearch(ht, 3, &probes) == NULL);
        assert(hashInsert(ht, rec(0)) == 0);           /* still rejects duplicates after rehash */
        for (int id = 0; id < 5000; id += 2) assert(hashDelete(ht, id * 7));
        assert(hashCount(ht) == 2500);
        freeHashTable(ht);
    }

    freeHashTable(NULL);   /* must be harmless */
    printf("test_hash: all tests passed\n");
    return 0;
}
