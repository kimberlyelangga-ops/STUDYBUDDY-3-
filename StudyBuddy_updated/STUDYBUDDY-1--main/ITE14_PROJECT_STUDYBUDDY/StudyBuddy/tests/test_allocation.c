#include <assert.h>
#include "engine.h"

static unsigned long long seed = 5;
static unsigned rnd(void) {
    seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned)(seed >> 33);
}

static int nearly(double a, double b) { return (a > b ? a - b : b - a) < 1e-9; }

int main(void) {
    long c = 0, calls = 0, ops = 0;

    /* the old test: exact is never worse than greedy */
    {
        Record a[3] = {{1,"A","a",5,1,75},{2,"B","b",5,2,90},{3,"C","c",4,3,60}};
        double g = greedyAllocate(a, 3, 150, &c);
        double d = dcAllocate(a, 2, 150, &calls);
        assert(d >= g - 1e-9);
        assert(dcAllocate(a, 2, 0, &calls) == 0.0);
    }

    /* edge cases */
    {
        Record a[2] = {{1,"A","a",5,1,100},{2,"B","b",5,1,200}};
        assert(greedyValue(a, 0, 100, SORT_BY_DENSITY, &c) == 0.0);
        assert(dpAllocate(a, 0, 100, &ops) == 0.0);
        assert(greedyValue(a, 2, 0, SORT_BY_DENSITY, &c) == 0.0);
        assert(dpAllocate(a, 2, 0, &ops) == 0.0);
        assert(greedyValue(a, 2, 50, SORT_BY_DENSITY, &c) == 0.0);     /* nothing fits */
        assert(dpAllocate(a, 2, 50, &ops) == 0.0);
        assert(nearly(dpAllocate(a, 2, 100, &ops), sessionValue(a[0])));  /* only the first fits */
        assert(nearly(dpAllocate(a, 2, 300, &ops), sessionValue(a[0]) + sessionValue(a[1])));
        calls = 0;
        assert(nearly(dcAllocate(a, 1, 300, &calls), sessionValue(a[0]) + sessionValue(a[1])));
    }

    /* a hand-made case where Greedy is NOT optimal (0/1 items):
       A: density 50, 60 min -> value 50.0       B, C: density 40, 50 min -> value 33.3 each
       Budget 100: Greedy takes A (best density) and then nothing else fits -> 50.0
                   the best choice is B + C -> 66.7 */
    {
        Record a[3] = {{1,"A","a",5,0,60},{2,"B","b",4,0,50},{3,"C","c",4,0,50}};
        double gd = greedyValue(a, 3, 100, SORT_BY_DENSITY, &c);
        double gp = greedyValue(a, 3, 100, SORT_BY_PRIORITY, &c);
        double dp = dpAllocate(a, 3, 100, &ops);
        calls = 0;
        double dc = dcAllocate(a, 2, 100, &calls);
        assert(nearly(gd, 50.0) && nearly(gp, 50.0));
        assert(nearly(dp, 2 * sessionValue(a[1])));
        assert(nearly(dc, dp));
        assert(dp > gd + 10.0);
    }

    /* random instances: DP == D&C, and neither greedy rule ever beats the optimum */
    {
        int greedyLost = 0;
        for (int t = 0; t < 300; t++) {
            Record inst[10];
            memset(inst, 0, sizeof(inst));
            for (int i = 0; i < 10; i++) {
                inst[i].id = i;
                inst[i].priority = 1 + (int)(rnd() % 5);
                inst[i].daysLeft = (int)(rnd() % 15);
                inst[i].duration = 15 + (int)(rnd() % 106);
            }
            int cap = 30 + (int)(rnd() % 400);
            double dp = dpAllocate(inst, 10, cap, &ops);
            calls = 0;
            double dc = dcAllocate(inst, 9, cap, &calls);
            double gd = greedyValue(inst, 10, cap, SORT_BY_DENSITY, &c);
            double gp = greedyValue(inst, 10, cap, SORT_BY_PRIORITY, &c);
            assert(nearly(dp, dc));
            assert(gd <= dp + 1e-9 && gp <= dp + 1e-9);
            if (gd < dp - 1e-9) greedyLost++;
        }
        assert(greedyLost > 0);   /* the experiment is only meaningful if greedy sometimes loses */
    }

    /* greedyAllocate does not modify its input */
    {
        Record a[3] = {{3,"C","c",1,9,60},{1,"A","a",5,0,60},{2,"B","b",3,3,60}};
        greedyAllocate(a, 3, 120, &c);
        assert(a[0].id == 3 && a[1].id == 1 && a[2].id == 2);
    }

    printf("test_allocation: all tests passed\n");
    return 0;
}
