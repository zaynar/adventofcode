#include <stdio.h>
#include <memory.h>
#include <assert.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <stdbool.h>

const char *slurp(const char *filename) {
    FILE *f = fopen("input.txt", "r");
    assert(f);

    char *ret = NULL;
    size_t size = 0;

    char buf[256];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f))) {
        ret = realloc(ret, size + n + 1);
        assert(ret);
        memcpy(ret + size, buf, n);
        size += n;
        ret[size] = '\0';
    }
    fclose(f);
    return ret;
}

bool try_unify(const char *buf, size_t len, char *pat, size_t pat_len) {
    for (size_t i = 0; i < pat_len && len > 0; ++i, ++buf, --len) {
        while (*buf == '\n') {
            ++buf;
            --len;
        }
        if (*buf == '\0') {
            break;
        }
        if (pat[i] == '?') {
            pat[i] = *buf;
        } else if (*buf != '?' && pat[i] != *buf) {
            return false;
        }
    }
    if (len <= 0) {
        return true;
    }
    return try_unify(buf, len, pat, pat_len);
}

size_t run_line(const char* title, const char* line) {
    char *pat = NULL;
    for (size_t pat_len = 1; pat_len <= strlen(line); ++pat_len) {
        pat = realloc(pat, pat_len);
        memset(pat, '?', pat_len);

        if (try_unify(line, strlen(line), pat, pat_len)) {
            return pat_len;
        }
    }

    assert(0);
    return 0;
}

void run(const char *filename) {
    FILE *f = fopen(filename, "r");
    assert(f);

    size_t part1 = 0;

    char buf[256];
    while (fscanf_s(f, "%s", buf, (unsigned)sizeof(buf)) == 1) {
        part1 += run_line(filename, buf);
    }
    fclose(f);

    printf("Part 1: %s: %d\n", filename, part1);
    printf("Part 2: %s: %d\n", filename, run_line(filename, slurp(filename)));

}

int main() {
    run("demo.txt");
    run("input.txt");
}
