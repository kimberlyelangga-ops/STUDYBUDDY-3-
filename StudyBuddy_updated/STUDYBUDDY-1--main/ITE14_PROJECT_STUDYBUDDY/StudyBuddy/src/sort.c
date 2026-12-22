#include "engine.h"

/* Compares two records under the chosen key. Records are passed by pointer
   (a Record is ~100 bytes, so passing by value would copy 200 bytes per
   comparison and distort the timings). Returns <0, 0 or >0. */
static int compareRecords(const Record *a, const Record *b, int mode, CmpCtx *st) {
    st->comparisons++;
    if (mode == SORT_BY_PRIORITY) {
        if (a->priority != b->priority)
            return b->priority - a->priority;   /* Higher priority first */
        return a->daysLeft - b->daysLeft;       /* Closer deadline first */
    }
    if (mode == SORT_BY_DENSITY) {
        double da = getDensity(*a), db = getDensity(*b);
        if (da != db) return (da > db) ? -1 : 1; /* Higher density first  */
        return a->id - b->id;                    /* Stable tie-break      */
    }
    return a->id - b->id;                        /* Ascending ID          */
}

static void swapRecords(Record *a, Record *b, CmpCtx *st) {
    Record temp = *a;
    *a = *b;
    *b = temp;
    st->swaps++;
}

int isSortedById(Record arr[], int n) {
    for (int i = 1; i < n; i++) {
        if (arr[i - 1].id > arr[i].id) return 0;
    }
    return 1;
}

/* 1. Insertion Sort: Best O(n), Avg/Worst O(n^2).
   "swaps" counts element shifts. */
void insertionSort(Record arr[], int n, int byPriority, CmpCtx *st) {
    for (int i = 1; i < n; i++) {
        Record key = arr[i];
        int j = i - 1;
        while (j >= 0 && compareRecords(&arr[j], &key, byPriority, st) > 0) {
            arr[j + 1] = arr[j];
            st->swaps++;
            j--;
        }
        arr[j + 1] = key;
    }
}

/* 2. Merge Sort: Theta(n log n) in all cases (Divide & Conquer), O(n) extra space.
   "swaps" counts element moves into the output. */
static void merge(Record arr[], Record aux[], int left, int mid, int right,
                  int byPriority, CmpCtx *st) {
    memcpy(aux + left, arr + left, (size_t)(right - left + 1) * sizeof(Record));

    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        if (compareRecords(&aux[i], &aux[j], byPriority, st) <= 0) arr[k++] = aux[i++];
        else                                                       arr[k++] = aux[j++];
        st->swaps++;
    }
    while (i <= mid)   { arr[k++] = aux[i++]; st->swaps++; }
    while (j <= right) { arr[k++] = aux[j++]; st->swaps++; }
}

static void mergeSortRec(Record arr[], Record aux[], int left, int right,
                         int byPriority, CmpCtx *st) {
    if (left < right) {
        int mid = left + (right - left) / 2;
        mergeSortRec(arr, aux, left, mid, byPriority, st);
        mergeSortRec(arr, aux, mid + 1, right, byPriority, st);
        merge(arr, aux, left, mid, right, byPriority, st);
    }
}

/* Recursive (top-down) merge sort */
void mergeSort(Record arr[], int left, int right, int byPriority, CmpCtx *st) {
    if (left >= right) return;
    Record *aux = (Record *)malloc((size_t)(right + 1) * sizeof(Record));
    if (aux == NULL) { fprintf(stderr, "mergeSort: out of memory\n"); return; }
    mergeSortRec(arr, aux, left, right, byPriority, st);
    free(aux);
}

/* Iterative (bottom-up) merge sort: merges runs of width 1, 2, 4, ... .
   Same Theta(n log n) comparisons as the recursive version, but no call stack. */
void mergeSortIterative(Record arr[], int n, int byPriority, CmpCtx *st) {
    if (n < 2) return;
    Record *aux = (Record *)malloc((size_t)n * sizeof(Record));
    if (aux == NULL) { fprintf(stderr, "mergeSortIterative: out of memory\n"); return; }
    for (int width = 1; width < n; width *= 2) {
        for (int left = 0; left < n - width; left += 2 * width) {
            int mid = left + width - 1;
            int right = left + 2 * width - 1;
            if (right > n - 1) right = n - 1;
            merge(arr, aux, left, mid, right, byPriority, st);
        }
    }
    free(aux);
}

/* 3. Heap Sort: Theta(n log n) in all cases, O(1) extra space */
static void heapify(Record arr[], int n, int i, int byPriority, CmpCtx *st) {
    int largest = i;
    int left = 2 * i + 1;
    int right = 2 * i + 2;

    if (left < n && compareRecords(&arr[left], &arr[largest], byPriority, st) > 0)
        largest = left;
    if (right < n && compareRecords(&arr[right], &arr[largest], byPriority, st) > 0)
        largest = right;

    if (largest != i) {
        swapRecords(&arr[i], &arr[largest], st);
        heapify(arr, n, largest, byPriority, st);
    }
}

void heapSort(Record arr[], int n, int byPriority, CmpCtx *st) {
    for (int i = n / 2 - 1; i >= 0; i--)
        heapify(arr, n, i, byPriority, st);

    for (int i = n - 1; i > 0; i--) {
        swapRecords(&arr[0], &arr[i], st);
        heapify(arr, i, 0, byPriority, st);
    }
}

/* 4. Quick Sort: Avg O(n log n), Worst O(n^2). */
static int partition(Record arr[], int low, int high, int byPriority, CmpCtx *st) {
    /* pivot = arr[high] (never moves during the loop, so a pointer is safe) */
    const Record *pivot = &arr[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (compareRecords(&arr[j], pivot, byPriority, st) < 0) {
            i++;
            if (i != j) swapRecords(&arr[i], &arr[j], st);
        }
    }
    if (i + 1 != high) swapRecords(&arr[i + 1], &arr[high], st);
    return i + 1;
}

/* Median-of-three: order arr[low], arr[mid], arr[high], then move the median
   to arr[high] so the same partition() can be used. */
static void medianOfThreeToEnd(Record arr[], int low, int high, int byPriority, CmpCtx *st) {
    int mid = low + (high - low) / 2;
    if (compareRecords(&arr[mid], &arr[low], byPriority, st) < 0)  swapRecords(&arr[mid], &arr[low], st);
    if (compareRecords(&arr[high], &arr[low], byPriority, st) < 0) swapRecords(&arr[high], &arr[low], st);
    if (compareRecords(&arr[high], &arr[mid], byPriority, st) < 0) swapRecords(&arr[high], &arr[mid], st);
    swapRecords(&arr[mid], &arr[high], st);   /* median -> pivot slot */
}

static void quickSortImpl(Record arr[], int low, int high, int byPriority, CmpCtx *st, int median3) {
    /* Recurse into the smaller side, loop on the larger: stack depth <= log2(n)
       even when the partitions are badly unbalanced. Time is unaffected. */
    while (low < high) {
        if (median3 && high - low >= 2) medianOfThreeToEnd(arr, low, high, byPriority, st);
        int pi = partition(arr, low, high, byPriority, st);
        if (pi - low < high - pi) {
            quickSortImpl(arr, low, pi - 1, byPriority, st, median3);
            low = pi + 1;
        } else {
            quickSortImpl(arr, pi + 1, high, byPriority, st, median3);
            high = pi - 1;
        }
    }
}

void quickSort(Record arr[], int low, int high, int byPriority, CmpCtx *st) {
    quickSortImpl(arr, low, high, byPriority, st, 0);
}

void quickSortMedian3(Record arr[], int low, int high, int byPriority, CmpCtx *st) {
    quickSortImpl(arr, low, high, byPriority, st, 1);
}
