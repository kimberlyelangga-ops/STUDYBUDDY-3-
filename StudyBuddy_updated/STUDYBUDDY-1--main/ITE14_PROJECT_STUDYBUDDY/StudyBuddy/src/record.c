#include "engine.h"
#include <errno.h>
#include <limits.h>

void clearInput(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void printTable(Record arr[], int n) {
    printf("\n  %-4s | %-16s | %-18s | %-8s | %-9s | %-6s\n",
           "ID", "Subject", "Topic", "Priority", "Days Left", "Mins");
    printf("  -------------------------------------------------------------------------\n");
    for (int i = 0; i < n; i++) {
        printf("  %-4d | %-16s | %-18s | %-8d | %-9d | %-6d\n",
               arr[i].id, arr[i].subject, arr[i].topic,
               arr[i].priority, arr[i].daysLeft, arr[i].duration);
    }
}

/* Reads one session per line: id|subject|topic|priority|daysLeft|duration
   Blank lines and lines starting with # are ignored. Returns the count. */
int loadRecords(const char *path, Record arr[], int maxRecords) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        printf("Cannot open %s. Run the program from the project root.\n", path);
        return 0;
    }
    char line[200];
    int n = 0;
    while (n < maxRecords && fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        Record r;
        if (sscanf(line, "%d|%39[^|]|%39[^|]|%d|%d|%d", &r.id, r.subject,
                   r.topic, &r.priority, &r.daysLeft, &r.duration) == 6
            && isValidRecord(&r))
            arr[n++] = r;
        else {
            line[strcspn(line, "\r\n")] = '\0';
            printf("Skipping malformed or out-of-range line in %s: %.60s\n", path, line);
        }
    }
    fclose(fp);
    return n;
}

int isValidRecord(const Record *r) {
    return r->id >= 0 &&
           r->priority >= 1 && r->priority <= 5 &&
           r->daysLeft >= 0 &&
           r->duration >= 1;
}

int readInt(const char *prompt, int min, int max, int *out) {
    char line[64];
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) return 0;   /* EOF */
        if (strchr(line, '\n') == NULL) {                         /* overlong line: discard the rest */
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
        }
        char *end;
        errno = 0;
        long v = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') end++;
        if (end != line && *end == '\0' && errno == 0 && v >= min && v <= max) {
            *out = (int)v;
            return 1;
        }
        printf("  Please enter a whole number from %d to %d.\n", min, max);
    }
}

int readText(const char *prompt, char *buf, int size) {
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(buf, size, stdin) == NULL) return 0;             /* EOF */
        if (strchr(buf, '\n') == NULL) {                           /* overlong line */
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
        }
        buf[strcspn(buf, "\r\n")] = '\0';
        if (buf[0] != '\0' && strchr(buf, '|') == NULL) return 1;
        printf("  Please enter some text (no '|' character).\n");
    }
}
