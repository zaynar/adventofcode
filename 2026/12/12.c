#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <memory.h>
#include <assert.h>

#define MAX_SIZE 19

typedef struct Room {
	char name;
	char rec[MAX_SIZE * MAX_SIZE];
	char mun[MAX_SIZE * MAX_SIZE];
} Room;

typedef struct Exit {
	int64_t x;
	int64_t y;
	int64_t steps;
} Exit;

typedef struct ExitList {
	int len;
	Exit *exit;
} ExitList;

int64_t ipow(int64_t n, int64_t e) {
	int64_t r = 1;
	while (e--) r *= n;
	return r;
}

// Hash table for memoising get_exits()
typedef struct HashEntry {
	char room;
	int depth;
	int64_t x;
	int64_t y;

	ExitList exits;
	struct HashEntry *next;
} HashEntry;

bool entry_equiv(HashEntry *a, HashEntry *b) {
	if (a->room != b->room) return false;
	if (a->depth != b->depth) return false;
	if (a->x != b->x) return false;
	if (a->y != b->y) return false;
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

uint64_t entry_hash(HashEntry *a) {
	uint64_t h = FNV_DEFAULT;

	fnv_hash64(&h, (void *)&a->room, sizeof(a->room));
	fnv_hash64(&h, (void *)&a->depth, sizeof(a->depth));
	fnv_hash64(&h, (void *)&a->x, sizeof(a->x));
	fnv_hash64(&h, (void *)&a->y, sizeof(a->y));
	return h;
}

#define HASH_BUCKETS (1024*1024)
typedef struct Hash {
	HashEntry *buckets[HASH_BUCKETS];
} Hash;

const HashEntry *hash_get(Hash *hash, HashEntry *key) {
	HashEntry *s = hash->buckets[entry_hash(key) % HASH_BUCKETS];
	while (s) {
		if (entry_equiv(s, key)) {
			return s;
		}
		s = s->next;
	}
	return NULL;
}

void hash_insert(Hash *hash, const HashEntry *s) {
	HashEntry *p = malloc(sizeof(HashEntry));
	assert(p);
	memcpy(p, s, sizeof(HashEntry));

	uint64_t bucket = entry_hash(p) % HASH_BUCKETS;
	p->next = hash->buckets[bucket];
	hash->buckets[bucket] = p;
}

// Get the list of reachable exits, for a given room and recursion depth, and given point on the edge of that room
ExitList get_exits(Hash *hash, Room *rooms, char room, int depth, int64_t x, int64_t y, int64_t grid_size) {
	HashEntry entry = { .room=room, .depth=depth, .x=x, .y=y };
	const HashEntry *found = hash_get(hash, &entry);
	if (found) {
		return found->exits;
	}

	int capacity = 8;
	int len = 0;
	Exit *exits = malloc(capacity * sizeof(Exit));
	assert(exits);

	//printf("%d> get_exits %c @ %jd,%jd\n", depth, room,  x, y);

	if (depth == 0) {
		// Mundane room: just do a normal BFS to find all the exits

		assert((y == grid_size/2 && (x == 0 || x == grid_size-1)) ||
			(x == grid_size/2 && (y == 0 || y == grid_size-1)));

#define MAX_OPEN 256
		int64_t open[MAX_OPEN][3] = { {x,y,0} };
		int head = 0, tail = 1;

		char visited[MAX_SIZE * MAX_SIZE];
		memcpy(visited, rooms[room].mun, sizeof(visited));

		while (head < tail) {
			int64_t *node = open[head++ % MAX_OPEN];

			int64_t x = node[0];
			int64_t y = node[1];
			int64_t steps = node[2];

			if (x < 0 || y < 0 || x >= grid_size || y >= grid_size) {
				if (steps > 1) { // skip the exit we just came in from
					if (capacity <= len) {
						capacity *= 2;
						exits = realloc(exits, capacity * sizeof(Exit));
						assert(exits);
					}
					exits[len].x = x;
					exits[len].y = y;
					exits[len].steps = steps;
					len++;
				}
				continue;
			}

			if (visited[x + y * MAX_SIZE] != '.') {
				continue;
			}
			visited[x + y * MAX_SIZE] = '@';

			for (int dir = 0; dir < 4; ++dir) {
				assert(tail - head < MAX_OPEN);
				open[tail % MAX_OPEN][0] = x + (dir == 0 ? -1 : dir == 1 ? 1 : 0);
				open[tail % MAX_OPEN][1] = y + (dir == 2 ? -1 : dir == 3 ? 1 : 0);
				open[tail % MAX_OPEN][2] = steps + 1;
				++tail;
			}
		}

	} else {

		// Recursive room:
		// Do a BFS through all the paths in this room.
		// 
		// For the current search node:
		//   From x,y, work out which array index of the current room we're in.
		//   Recursively get all the exits of that room (in its local coordinate space), at depth-1.
		//   Then map the coordinates back into our coordinate space,
		//   and add those new coordinates to our search.
		//   When we reach the edge of the current room, that's an exit.

		int64_t open[MAX_OPEN][3] = { {x,y,0} };
		int head = 0, tail = 1;

		while (head < tail) {
			int64_t *node = open[head++ % MAX_OPEN];

			int64_t x = node[0];
			int64_t y = node[1];
			int64_t steps = node[2];

			//printf("%d> Step %jd,%jd [%jd]\n", depth, x, y, steps);

			int64_t s = ipow(grid_size, depth);
			// x0,y0 are 0..grid_size, array index in current room
			// x1,y1 are position relative to that array index
			int64_t x0 = x >= 0 ? x / s : ((x - s-1) / s);
			int64_t y0 = y >= 0 ? y / s : ((y - s-1) / s);
			int64_t x1 = x - x0 * s;
			int64_t y1 = y - y0 * s;

			if (x0 < 0 || y0 < 0 || x0 >= grid_size || y0 >= grid_size) {
				if (capacity <= len) {
					capacity *= 2;
					exits = realloc(exits, capacity * sizeof(Exit));
					assert(exits);
				}
				exits[len].x = x;
				exits[len].y = y;
				exits[len].steps = steps;
				len++;
				//printf("%d> Exit %jd,%jd [%jd]\n", depth, x, y, steps);
				continue;
			}

			ExitList subexits = get_exits(hash, rooms, rooms[room].rec[x0 + y0 * MAX_SIZE], depth - 1, x1, y1, grid_size);

			for (int i = 0; i < subexits.len; ++i) {
				assert(tail - head < MAX_OPEN);
				open[tail % MAX_OPEN][0] = x0 * s + subexits.exit[i].x;
				open[tail % MAX_OPEN][1] = y0 * s + subexits.exit[i].y;
				open[tail % MAX_OPEN][2] = steps + subexits.exit[i].steps;
				++tail;
			}
		}
	}

	//for (int i = 0; i < len; ++i) {
	//	printf("  Exit %jd,%jd [%jd]\n", exits[i].x, exits[i].y, exits[i].steps);
	//}

	entry.exits.len = len;
	entry.exits.exit = exits;
	hash_insert(hash, &entry);

	return (ExitList){ len, exits };
}

void run(const char *title, const char *filename, int64_t grid_size) {
	FILE *f = fopen(filename, "r");
	assert(f);

	int num_rooms = 0;
	Room rooms[128] = {0};

	Room room;
	while (fscanf(f, "Room \"%c\":\n\n", &room.name) == 1) {
		int c;
		for (int y = 0; y < grid_size; ++y) {
			for (int x = 0; x < grid_size; ++x) {
				c = fgetc(f);
				assert(c > 0);
				room.rec[x + y * MAX_SIZE] = c;
			}
			c = fgetc(f);
			if (c == '\r') c = fgetc(f);
			assert(c == '\n');
		}

		c = fgetc(f);
		if (c == '\r') c = fgetc(f);
		assert(c == '\n');
		
		for (int y = 0; y < grid_size; ++y) {
			for (int x = 0; x < grid_size; ++x) {
				c = fgetc(f);
				assert(c == '#' || c == '.');
				room.mun[x + y * MAX_SIZE] = c;
			}
			c = fgetc(f);
			if (c == '\r') c = fgetc(f);
			assert(c == '\n');
		}

		c = fgetc(f);
		if (c == '\r') c = fgetc(f);
		assert(c == '\n' || c == EOF);
		c = fgetc(f);
		if (c == '\r') c = fgetc(f);
		assert(c == '\n' || c == EOF);

		rooms[room.name] = room;
	}

	fclose(f);

	Hash *hash = calloc(1, sizeof(Hash));

	if (0) {
		for (int i = 0; i < 128; ++i) {
			if (!rooms[i].name) continue;
			printf("Room %c:\n", rooms[i].name);
			for (int y = 0; y < grid_size; ++y) {
				for (int x = 0; x < grid_size; ++x) {
					printf("%c", rooms[i].mun[x + y*MAX_SIZE]);
				}
				printf("\n");
			}

			ExitList exits = get_exits(hash, rooms, rooms[i].name, 0, 0, grid_size/2, grid_size);
			for (int i = 0; i < exits.len; ++i) {
				printf("Exit %jd,%jd [%jd]\n", exits.exit[i].x, exits.exit[i].y, exits.exit[i].steps);
			}
		}
	}

	int64_t part1 = 0;

	int depth = 9;
	//for (int j = 0; j < ipow(5, depth); ++j)
	{
		// Fortunately we don't need to try every j, the middle one is the solution
		int64_t j = ipow(grid_size, depth)/2;

		int64_t x = 0;
		int64_t y = grid_size/2 + grid_size*j;

		//ExitList exits = get_exits(rooms, 'T', 1, x, y, grid_size);
		ExitList exits = get_exits(hash, rooms, 'T', depth, x, y, grid_size);

		for (int i = 0; i < exits.len; ++i) {
			printf("@@ Path %jd,%jd -> %jd,%jd [%jd]\n", x, y, exits.exit[i].x, exits.exit[i].y, exits.exit[i].steps);
			part1 = exits.exit[i].steps - 1;
		}
	}

	printf("Part 1: %s: %jd\n", title, part1);
}

int main() {
	run("example", "example.txt", 5);
	run("input", "input.txt", 19);
}