#include <assert.h>
#include "engine.h"

int main(void) {
    /* valid / invalid records */
    {
        Record ok = {1, "S", "T", 3, 0, 30};
        assert(isValidRecord(&ok));
        Record r = ok; r.priority = 0;   assert(!isValidRecord(&r));
        r = ok;        r.priority = 6;   assert(!isValidRecord(&r));
        r = ok;        r.duration = 0;   assert(!isValidRecord(&r));
        r = ok;        r.daysLeft = -1;  assert(!isValidRecord(&r));
        r = ok;        r.id = -4;        assert(!isValidRecord(&r));
    }

    /* loadRecords skips comments, blanks, malformed and out-of-range lines */
    {
        const char *path = "test_record_tmp.txt";
        FILE *fp = fopen(path, "w");
        assert(fp != NULL);
        fputs("# header comment\n"
              "\n"
              "101|Data Structures|Hash Tables|5|2|90\n"
              "102|Calculus|Limits|9|2|90\n"        /* priority out of range */
              "103|Physics|Kinematics|2|10|0\n"     /* zero duration */
              "not a record at all\n"
              "104|English|Essay|2|14|90\r\n"       /* Windows line ending */
              "105|Programming|Pointers|4|3|75", fp);   /* no trailing newline */
        fclose(fp);

        Record arr[10];
        int n = loadRecords(path, arr, 10);
        assert(n == 3);
        assert(arr[0].id == 101 && arr[1].id == 104 && arr[2].id == 105);
        assert(strcmp(arr[0].subject, "Data Structures") == 0);

        assert(loadRecords(path, arr, 2) == 2);      /* respects the capacity */
        remove(path);
        assert(loadRecords("does_not_exist.txt", arr, 10) == 0);
    }

    printf("test_record: all tests passed\n");
    return 0;
}
