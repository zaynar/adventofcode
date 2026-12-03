#include <stdio.h>
#include <memory.h>
#include <assert.h>
#include <stdlib.h>
#include <time.h>

#define GRID_SIZE 150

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

void run(const char *title, const char* input) {
    char grid[GRID_SIZE][GRID_SIZE] = {0};

    int x = 0, y = 0;
    for (const char* p = input; *p; ++p) {
        if (*p == '\n') {
            x = 0;
            y++;
            assert(y < GRID_SIZE);
        }
        else {
            grid[y][x++] = *p;
            assert(x < GRID_SIZE);
        }
    }

    clock_t t0 = clock();

#define TREE(x, y) ((x) >= 0 && (y) >= 0 && (x) < GRID_SIZE && (y) < GRID_SIZE && grid[y][x] == '#')

    int part1 = 0;

    for (int y = 0; y < GRID_SIZE; ++y) {
        for (int x = 0; x < GRID_SIZE; ++x) {
            if (!TREE(x, y)) {
                continue;
            }
            for (int d = 1; d < GRID_SIZE; ++d) {
                if (TREE(x + d, y) && TREE(x + d, y + d) && TREE(x, y + d)) {
                    ++part1;
                }
            }
        }
    }

    int part2 = 0;

    for (int y0 = 0; y0 < GRID_SIZE; ++y0) {
        for (int x0 = 0; x0 < GRID_SIZE; ++x0) {
            if (!TREE(x0, y0)) {
                continue;
            }

            for (int dy = 0; dy < GRID_SIZE; ++dy) {
                for (int dx = 1; dx < GRID_SIZE; ++dx) {
                    if (TREE(x0 + dx, y0 + dy) && TREE(x0 + dx - dy, y0 + dy + dx) && TREE(x0 - dy, y0 + dx)) {
                        ++part2;
                    }
                }
            }
        }
    }

    clock_t t1 = clock();

    printf("Part 1: %s: %d\n", title, part1);
    printf("Part 2: %s: %d\n", title, part2);

    printf("%f msecs\n", 1000.0 * (t1 - t0) / (double)CLOCKS_PER_SEC);
}

int main() {
	run("example", "#.###\n.##.#\n##.##\n.#.#.\n.##.#\n");
    run("input", slurp("input.txt"));
}