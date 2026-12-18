#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_LEN 2048
#define MAX_ROWS 4096

static int split_csv(char *line, char **fields, int max)
{
    int n = 0;
    char *p = line;

    if (max <= 0)
        return 0;
    fields[n++] = p;
    while (*p != '\0' && n < max) {
        if (*p == ',') {
            *p = '\0';
            fields[n++] = p + 1;
        }
        p++;
    }
    return n;
}

static int read_selected(const char *path, const char *param, int value,
                         int has_filter, char rows[][LINE_LEN], int max,
                         int *count, char *header, size_t header_cap)
{
    FILE *f;
    char line[LINE_LEN];
    char *fields[64];
    int nfields;
    int pidx = -1;
    int vidx = -1;
    int first = 1;

    *count = 0;
    header[0] = '\0';
    f = fopen(path, "r");
    if (f == NULL) {
        perror(path);
        return 0;
    }
    while (fgets(line, sizeof line, f) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
            line[len - 1] = '\0';
        if (first) {
            snprintf(header, header_cap, "%s", line);
            first = 0;
            if (has_filter) {
                nfields = split_csv(line, fields, 64);
                for (int i = 0; i < nfields; i++) {
                    if (strcmp(fields[i], "param") == 0)
                        pidx = i;
                    else if (strcmp(fields[i], "value") == 0)
                        vidx = i;
                }
                if (pidx < 0 || vidx < 0) {
                    fprintf(stderr, "%s: missing param/value columns for filter\n", path);
                    fclose(f);
                    return 0;
                }
            }
            continue;
        }
        if (*count >= max) {
            fprintf(stderr, "%s: too many matching rows\n", path);
            fclose(f);
            return 0;
        }
        nfields = split_csv(line, fields, 64);
        if (has_filter) {
            if (nfields <= pidx || nfields <= vidx)
                continue;
            if (strcmp(fields[pidx], param) != 0 || atoi(fields[vidx]) != value)
                continue;
        }
        snprintf(rows[*count], LINE_LEN, "%s", line);
        (*count)++;
    }
    fclose(f);
    return 1;
}

int main(int argc, char **argv)
{
    const char *file1 = NULL;
    const char *file2 = NULL;
    const char *param = NULL;
    int value = 0;
    int have_param = 0;
    int have_value = 0;
    int has_filter;
    int i;
    char h1[LINE_LEN];
    char h2[LINE_LEN];
    static char r1[MAX_ROWS][LINE_LEN];
    static char r2[MAX_ROWS][LINE_LEN];
    int n1 = 0;
    int n2 = 0;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--param") == 0 && i + 1 < argc) {
            param = argv[++i];
            have_param = 1;
        } else if (strcmp(argv[i], "--value") == 0 && i + 1 < argc) {
            value = atoi(argv[++i]);
            have_value = 1;
        } else if (file1 == NULL) {
            file1 = argv[i];
        } else if (file2 == NULL) {
            file2 = argv[i];
        } else {
            fprintf(stderr, "usage: compare_csv [--param NAME --value N] FILE1 FILE2\n");
            return 2;
        }
    }
    if (file1 == NULL || file2 == NULL || have_param != have_value) {
        fprintf(stderr, "usage: compare_csv [--param NAME --value N] FILE1 FILE2\n");
        return 2;
    }
    has_filter = have_param;
    if (has_filter && param == NULL) {
        fprintf(stderr, "--value needs --param\n");
        return 2;
    }

    if (!read_selected(file1, param, value, has_filter, r1, MAX_ROWS, &n1, h1, sizeof h1))
        return 1;
    if (!read_selected(file2, param, value, has_filter, r2, MAX_ROWS, &n2, h2, sizeof h2))
        return 1;

    if (strcmp(h1, h2) != 0) {
        printf("HEADER MISMATCH\n");
        return 1;
    }
    if (n1 != n2) {
        printf("ROW COUNT MISMATCH: %d vs %d%s\n", n1, n2,
               has_filter ? " (filtered)" : "");
        return 1;
    }
    for (i = 0; i < n1; i++) {
        if (strcmp(r1[i], r2[i]) != 0) {
            printf("MISMATCH at row %d\n%s\nvs\n%s\n", i + 1, r1[i], r2[i]);
            return 1;
        }
    }
    printf("OK: %d rows match%s\n", n1, has_filter ? " (filtered)" : "");
    return 0;
}