#define MAX_ROBOTS 12
#define GRID_W 128
#define GRID_H 64

#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <memory.h>
#include <malloc.h>
#include <inttypes.h>

typedef struct Grid {
    char grid[GRID_W * GRID_H];
} Grid;

typedef struct State {
    uint16_t steps;
    uint8_t current;
    uint8_t num_robots;
    uint16_t robots[MAX_ROBOTS];
    struct State *next;
} State;

void state_print(State *a) {
    printf("{steps=%d current=%d robots=[", a->steps, a->current);
    for (int i = 0; i < a->num_robots; ++i) {
        printf("(%d,%d) ", a->robots[i] % GRID_W, a->robots[i] / GRID_W);
    }
    printf("]\n");
}

bool state_equiv(State *a, State *b) {
    if (a->current != b->current) return false;
    if (a->num_robots != b->num_robots) return false;
    for (int i = 0; i < a->num_robots; ++i) {
        if (a->robots[i] != b->robots[i]) return false;
    }
    return true;
}

#define FNV_DEFAULT 0xCBF29CE484222325ull
void fnv_hash64(uint64_t *h, const uint8_t *buf, size_t len) {
    while (len) {
        *h ^= *buf++;
        *h *= 0x100000001B3ull;
        len--;
    }
}

uint64_t state_hash(State *a) {
    uint64_t h = FNV_DEFAULT;

    fnv_hash64(&h, (void *)&a->current, sizeof(a->current));
    fnv_hash64(&h, (void *)&a->num_robots, sizeof(a->num_robots));
    fnv_hash64(&h, (void *)&a->robots, sizeof(a->robots[0]) * a->num_robots);
    return h;
}

#define HASH_BUCKETS (1024*1024*32)
typedef struct Hash {
    State *buckets[HASH_BUCKETS];
} Hash;

const State *hash_get(Hash *hash, State *key) {
    State *s = hash->buckets[state_hash(key) % HASH_BUCKETS];
    while (s) {
        if (state_equiv(s, key)) {
            return s;
        }
        s = s->next;
    }
    return NULL;
}

void hash_insert(Hash *hash, const State *s) {
    State *p = malloc(sizeof(State));
    assert(p);
    memcpy(p, s, sizeof(State));

    uint64_t bucket = state_hash(p) % HASH_BUCKETS;
    p->next = hash->buckets[bucket];
    hash->buckets[bucket] = p;
}

#define QUEUE_SIZE (1024*1024*32)

uint64_t solve(const char *title, Grid *grid, State *initial, int part) {
    //printf("Solve: %d\n", initial->num_robots);

    Hash *visited = calloc(1, sizeof(Hash));

    State *open = calloc(QUEUE_SIZE, sizeof(State));
    int open_start = 0;
    int open_end = 1;
    open[0] = *initial;
    hash_insert(visited, initial);

    while (open_start < open_end) {
        State state = open[open_start++ % QUEUE_SIZE];

        //static int k;
        //if (k++ % 10000 == 0) {
        //    printf("Open: (sz=%d) ", open_end - open_start); state_print(&state);
        //}

        //printf("Visiting "); state_print(&state);

        bool solved = true;
        if (part == 1) {
            solved = grid->grid[state.robots[state.current]] == 'S' && ++state.current == state.num_robots;
        } else {
            for (int i = 0; i < state.num_robots; ++i) {
                if (grid->grid[state.robots[i]] != 'S') {
                    solved = false;
                    break;
                }
            }
        }

        if (solved) {
            printf("Solved, %d steps (queue size %d)\n", state.steps, open_end - open_start);

            free(visited);
            free(open);
            return state.steps;
        }

        for (int dir = 0; dir < 4; ++dir) {
            int offset[4] = { -1, +1, -GRID_W, +GRID_W };

            State n = state;
            n.steps++;
            bool moved = false;

            for (int i = 0; i < state.num_robots; ++i) {
                if (part == 2 || i == state.current) {
                    if (grid->grid[n.robots[i] + offset[dir]] != '#') {
                        n.robots[i] += offset[dir];
                        moved = true;
                    }
                }
            }

            if (moved && !hash_get(visited, &n)) {
                assert(open_end + 1 - open_start < QUEUE_SIZE);
                open[open_end++ % QUEUE_SIZE] = n;
                hash_insert(visited, &n);
            }
        }
    }

    assert(!"not solved");
    return 0;
}

void run(const char *title, const char *filename) {
    Grid grid = {0};
    State state = {0};
    
    FILE *f = fopen(filename, "r");
    assert(f);

    uint64_t part1 = 1;
    uint64_t part2 = 1;

    int x = 0, y = 0;
    char c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n' && x == 0) {
            part1 *= solve(title, &grid, &state, 1);
            part2 *= solve(title, &grid, &state, 2);
            memset(&grid, 0, sizeof(grid));
            memset(&state, 0, sizeof(state));
            x = 0;
            y = 0;
        } else if (c == '\n') {
            x = 0;
            y++;
        } else if (c == '\r') {
            continue;
        } else if (c == '@') {
            assert(state.num_robots < MAX_ROBOTS);
            state.robots[state.num_robots++] = y * GRID_W + x;
            grid.grid[y * GRID_W + x] = '.';
            x++;
        } else if (c == 'S' || c == '.' || c == '#') {
            grid.grid[y * GRID_W + x] = c;
            x++;
        } else {
            assert(0);
        }
    }
    if (y) {
        part1 *= solve(title, &grid, &state, 1);
        part2 *= solve(title, &grid, &state, 2);
    }

    fclose(f);

    printf("Part 1: %s: %" PRIu64 "\n", title, part1);
    printf("Part 2: %s: %" PRIu64 "\n", title, part2);
}

int main() {
    run("example", "example.txt");
    run("input", "input.txt");
}
