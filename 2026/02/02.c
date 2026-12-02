#include <stdio.h>
#include <memory.h>
#include <assert.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>

static const int colour_idx[256] = {
    ['r'] = 0,
    ['o'] = 1,
    ['y'] = 2,
    ['g'] = 3,
    ['b'] = 4,
    ['v'] = 5,
};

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
    return ret;
}

void run(const char *program, const char *title) {
    int counts[6] = {0};

    {
        int pos = 0;
        for (const char* p = program; *p; ++p) {
            if (isalpha(*p)) {
                counts[colour_idx[*p]]++;
                pos += 1 + (colour_idx[*p] - pos % 6 - 1 + 6) % 6;
            }
        }
        printf("Part 1: %s: %d\n", title ? title : program, pos);
    }

    {
        int pos = 0;
        
        int cur = 0;
        while (true) {
            int next = -1;
            for (int i = 0; i < 6; ++i) {
                if (counts[(cur + 6 - i) % 6]) {
                    next = (cur + 6 - i) % 6;
                    break;
                }
            }

            if (next == -1) {
                break;
            }

            pos += 1 + (next - pos % 6 - 1 + 6) % 6;
            pos += 6 * (counts[next] - 1);
            counts[next] = 0;

            cur = next;
        }

        printf("Part 2: %s: %d\n", title ? title : program, pos);
    }
}

int main() {
    run("obbvb", NULL);
    run("roygbv", NULL);
    run("vbgyor", NULL);
    run("vvvvvv", NULL);

    run("rybryb", NULL);
    run("vrvbvg", NULL);
    run("groovyyoyo", NULL);
    run("roygbvroygbvroygbv", NULL);

    run(slurp("input.txt"), "input.txt");
}
