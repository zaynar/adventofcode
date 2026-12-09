#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>

const char *slurp(const char *filename) {
	FILE *f = fopen(filename, "r");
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

#define GRID_SIZE 142
//#define GRID_SIZE 16

typedef struct Cursor {
	int x, y, dx, dy;
} Cursor;


struct Connections {
	int u, r, d, l; // 0 = unknown, -1 = no connection, 1 = connection
} connections[128] = {
	['.'] = { 0, 0, 0, 0 },
	['#'] = { -1, -1, -1, -1 },
	['|'] = { 1, -1, 1, -1 },
	['-'] = { -1, 1, -1, 1 },
	['F'] = { -1, 1, 1, -1 },
	['7'] = { -1, -1, 1, 1 },
	['L'] = { 1, 1, -1, -1 },
	['J'] = { 1, -1, -1, 1 },
};

//const char pieces[] = "|-F7LJ";
const char pieces[] = "F7LJ|-";

int costs[128] = {
	['.'] = 0,
	['#'] = 0,
	['|'] = 2,
	['-'] = 3,
	['F'] = 5,
	['7'] = 7,
	['L'] = 11,
	['J'] = 13,
};

void print_grid(char grid[GRID_SIZE][GRID_SIZE]) {
	for (int y = 0; y < GRID_SIZE; ++y) {
		for (int x = 0; x < GRID_SIZE; ++x) {
			printf("%c", grid[y][x]);
		}
		printf("\n");
	}
	printf("\n");
}

void print_cycle_grid(char grid[GRID_SIZE][GRID_SIZE], uint16_t cycle_grid[GRID_SIZE][GRID_SIZE]) {
	for (int y = 0; y < GRID_SIZE; ++y) {
		for (int x = 0; x < GRID_SIZE; ++x) {
			if (grid[y][x] == '#' || grid[y][x] == '.') {
				printf("%c", grid[y][x]);
			} else {
				printf("%c", '0' + (cycle_grid[y][x] % 64));
			}
		}
		printf("\n");
	}
	printf("\n");
}

void print_connected(char grid[GRID_SIZE][GRID_SIZE], uint8_t connected[GRID_SIZE][GRID_SIZE], Cursor cur, Cursor curb) {
	for (int y = 0; y < GRID_SIZE; ++y) {
		for (int x = 0; x < GRID_SIZE; ++x) {
			if (x == cur.x && y == cur.y) {
				printf("@");
			} else if (x == curb.x && y == curb.y) {
				printf("@");
			} else if (grid[y][x] == '#' || grid[y][x] == '.') {
				printf("%c", grid[y][x]);
			} else {
				printf("%c", connected[y][x] ? ' ' : grid[y][x]);
			}
		}
		printf("\n");
	}
	printf("\n");
}

bool compat(struct Connections n, char piece) {
	// n is the connections from neighbours (some may be 0 / unknown)
	
	struct Connections c = connections[piece];
	if (n.u && n.u != c.u) return false;
	if (n.d && n.d != c.d) return false;
	if (n.l && n.l != c.l) return false;
	if (n.r && n.r != c.r) return false;
	return true;
}

int find_pieces(struct Connections n, char options[6]) {
	int num = 0;
	for (const char *p = pieces; *p; ++p) {
		if (compat(n, *p)) {
			options[num++] = *p;
		}
	}
	return num;
}

bool deduce(char grid[GRID_SIZE][GRID_SIZE]) {
	bool dirty = false;
	for (int y = 1; y < GRID_SIZE - 1; ++y) {
		for (int x = 1; x < GRID_SIZE - 1; ++x) {
			if (grid[y][x] != '.') {
				continue;
			}

			struct Connections c;
			c.u = connections[grid[y-1][x]].d;
			c.d = connections[grid[y+1][x]].u;
			c.l = connections[grid[y][x-1]].r;
			c.r = connections[grid[y][x+1]].l;

			char options[6];
			if (find_pieces(c, options) == 1) {
				grid[y][x] = options[0];
				dirty = true;
			}
		}
	}
	return dirty;
}

int cycle_length(char grid[GRID_SIZE][GRID_SIZE], int x0, int y0, uint16_t cycle_grid[GRID_SIZE][GRID_SIZE], uint16_t cyc, int *endx, int *endy) {
	for (int mode = 0; mode < 2; ++mode) {
		int x = x0;
		int y = y0;

		int dx, dy;
		if (mode == 0) {
			switch (grid[y][x]) {
			case '|': case 'L': case 'J': dx = 0; dy = -1; break;
			case 'F': case '7': dx = 0; dy = 1; break;
			case '-': dx = 1; dy = 0; break;
			default: assert(0);
			}
		} else {
			switch (grid[y][x]) {
			case '|': dx = 0; dy = 1; break;
			case 'L': dx = 1; dy = 0; break;
			case 'J': dx = -1; dy = 0; break;
			case 'F': dx = 1; dy = 0; break;
			case '7': dx = -1; dy = 0; break;
			case '-': dx = -1; dy = 0; break;
			default: assert(0);
			}
		}

		int len = 0;
		bool deadend = false;
		do {
			if (cycle_grid) {
				cycle_grid[y][x] = cyc;
			}

			x += dx;
			y += dy;
			++len;

			switch (grid[y][x]) {
			case '|':
				assert(dx == 0);
				break;
			case '-':
				assert(dy == 0);
				break;
			case 'F':
				if (dx == -1) {
					dx = 0;
					dy = 1;
				} else {
					assert(dy == -1);
					dx = 1;
					dy = 0;
				}
				break;
			case '7':
				if (dx == 1) {
					dx = 0;
					dy = 1;
				} else {
					assert(dy == -1);
					dx = -1;
					dy = 0;
				}
				break;
			case 'L':
				if (dx == -1) {
					dx = 0;
					dy = -1;
				} else {
					assert(dy == 1);
					dx = 1;
					dy = 0;
				}
				break;
			case 'J':
				if (dx == 1) {
					dx = 0;
					dy = -1;
				} else {
					assert(dy == 1);
					dx = -1;
					dy = 0;
				}
				break;
			case '.':
				deadend = true;
				if (endx) *endx = x;
				if (endy) *endy = y;
				break;
			case '#':
				assert(0);
				break;
			default:
				assert(0);
			}

		} while (!deadend && !(x == x0 && y == y0));

		if (!deadend) {
			return len;
		}
	}
	return 0;
}

bool turn(char grid[GRID_SIZE][GRID_SIZE], Cursor *cur) {
	switch (grid[cur->y][cur->x]) {
	case '|':
		assert(cur->dx == 0);
		break;
	case '-':
		assert(cur->dy == 0);
		break;
	case 'F':
		if (cur->dx == -1) {
			cur->dx = 0;
			cur->dy = 1;
		} else {
			assert(cur->dy == -1);
			cur->dx = 1;
			cur->dy = 0;
		}
		break;
	case '7':
		if (cur->dx == 1) {
			cur->dx = 0;
			cur->dy = 1;
		} else {
			assert(cur->dy == -1);
			cur->dx = -1;
			cur->dy = 0;
		}
		break;
	case 'L':
		if (cur->dx == -1) {
			cur->dx = 0;
			cur->dy = -1;
		} else {
			assert(cur->dy == 1);
			cur->dx = 1;
			cur->dy = 0;
		}
		break;
	case 'J':
		if (cur->dx == 1) {
			cur->dx = 0;
			cur->dy = -1;
		} else {
			assert(cur->dy == 1);
			cur->dx = -1;
			cur->dy = 0;
		}
		break;
	case '.':
		return false;
	case '#':
		assert(0);
		break;
	default:
		assert(0);
	}

	return true;
}


bool advance_cursor(char grid[GRID_SIZE][GRID_SIZE], Cursor *cur) {
	cur->x += cur->dx;
	cur->y += cur->dy;

	return turn(grid, cur);
}

int fill_cycle_grid_0(char grid[GRID_SIZE][GRID_SIZE], uint16_t cycle_grid[GRID_SIZE][GRID_SIZE], int *endx, int *endy) {
	uint16_t cyc = 1;

	int max = 0;

	for (int y = 1; y < GRID_SIZE - 1; ++y) {
		for (int x = 1; x < GRID_SIZE - 1; ++x) {
			if (cycle_grid[y][x] || grid[y][x] == '.' || grid[y][x] == '#') {
				continue;
			}

			int len = cycle_length(grid, x, y, cycle_grid, cyc, endx, endy);
			++cyc;
			max = len > max ? len : max;

			return max;
		}
	}
	return max;
}

int fill_cycle_grid(char grid[GRID_SIZE][GRID_SIZE], uint16_t cycle_grid[GRID_SIZE][GRID_SIZE], int *endx, int *endy) {
	uint16_t cyc = 1;

	int max = 0;

	for (int y = 1; y < GRID_SIZE - 1; ++y) {
		for (int x = 1; x < GRID_SIZE - 1; ++x) {
			if (cycle_grid[y][x] || grid[y][x] == '.' || grid[y][x] == '#') {
				continue;
			}

			int len = cycle_length(grid, x, y, cycle_grid, cyc, cyc == 1 ? endx : NULL, cyc == 1 ? endy : NULL);
			++cyc;
			max = len > max ? len : max;
		}
	}
	return max;
}

/*

Grid contains confirmed pieces, & flag if this is connected to (1,1)
Start with cursor at (1,1), direction (1,0)
If that piece is confirmed: advance cursor
Otherwise find possible pieces:
 Not connecting back to loop 0, *unless* we have filled every square
 Not violating neighbour shapes
 Speculatively try each one:
  Clone state
  Add guess
  Recalc definite pieces
  Recurse

 */

bool check_reachable(char grid[GRID_SIZE][GRID_SIZE], uint8_t connected[GRID_SIZE][GRID_SIZE], Cursor cur, Cursor curb) {
	uint8_t reachable[GRID_SIZE][GRID_SIZE] = {0};

	int nx = cur.x;// + cur.dx;
	int ny = cur.y;// + cur.dy;

#define STACK_SIZE 32*1024
	int open[STACK_SIZE][2] = { {nx, ny} };
	size_t open_len = 1;
	//reachable[ny][nx] = 1;

	while (open_len) {
		--open_len;
		int x = open[open_len][0];
		int y = open[open_len][1];
		assert(x >= 0 && y >= 0 && x < GRID_SIZE && y < GRID_SIZE);

		if (reachable[y][x]) {
			continue;
		}

		if (grid[y][x] == '#') {
			continue;
		}
		reachable[y][x] = 1;

		if (!connected[y][x]) {
			assert(open_len + 4 < STACK_SIZE);
			open[open_len][0] = x-1;
			open[open_len][1] = y;
			++open_len;
			open[open_len][0] = x+1;
			open[open_len][1] = y;
			++open_len;
			open[open_len][0] = x;
			open[open_len][1] = y-1;
			++open_len;
			open[open_len][0] = x;
			open[open_len][1] = y+1;
			++open_len;
		}
	}

	if (!reachable[curb.y][curb.x]) {
		printf("Cannot close loop\n");
		return false;
	}

	for (int y = 1; y < GRID_SIZE - 1; ++y) {
		for (int x = 1; x < GRID_SIZE - 1; ++x) {
			if (grid[y][x] != '#' && !connected[y][x] && !reachable[y][x]) {
				printf("Cannot reach %d,%d\n", x, y);
				return false;
			}
		}
	}

	return true;
}

bool solve2(char grid[GRID_SIZE][GRID_SIZE], uint8_t connected[GRID_SIZE][GRID_SIZE], Cursor cur, Cursor curb, int total_pieces, int len) {

	// Fill in any squares we're definite about
	bool dirty;
	do {
		bool complete = true;
		dirty = false;
		for (int y = 1; y < GRID_SIZE - 1; ++y) {
			for (int x = 1; x < GRID_SIZE - 1; ++x) {
				if (grid[y][x] != '.') {
					continue;
				}
				complete = false;

				struct Connections c;
				c.u = connections[grid[y-1][x]].d;
				c.d = connections[grid[y+1][x]].u;
				c.l = connections[grid[y][x-1]].r;
				c.r = connections[grid[y][x+1]].l;

				char options[6];
				int found = find_pieces(c, options);
				if (found == 0) {
					// This cannot be a valid solution
					//printf("Invalid at %d,%d\n", x, y);
					return false;
				}
				if (found == 1) {
					grid[y][x] = options[0];

					int cyc = cycle_length(grid, x, y, NULL, 0, NULL, NULL);
					if (cyc && cyc != total_pieces) {
						//printf("Invalid cycle %d/%d at %d,%d\n", cyc, total_pieces, x, y);
						return false;
					}

					dirty = true;
				}
			}
		}
	} while (dirty);

	while (advance_cursor(grid, &cur)) {
		++len;

		if (connected[cur.y][cur.x]) {
			printf("Cycled, %d/%d\n", len, total_pieces);
			if (len >= total_pieces) {
				return true;
			} else {
				return false;
			}
		} else {
			connected[cur.y][cur.x] = 1;
		}
	}

	static int ctr;
	int step = ctr++;

	if (step % 1000 == 0) {
		print_grid(grid);
		print_connected(grid, connected, cur, curb);
		printf("Cursor: %d,%d %d,%d\n", cur.x, cur.y, cur.dx, cur.dy);
	}

	// Floodfill outwards from one cursor.
	// If we can't reach the other cursor, fail.
	// If any non-# cell is unreachable, fail.
	if (!check_reachable(grid, connected, cur, curb)) {
		return false;
	}

	struct Connections c;
	c.u = connections[grid[cur.y-1][cur.x]].d;
	c.d = connections[grid[cur.y+1][cur.x]].u;
	c.l = connections[grid[cur.y][cur.x-1]].r;
	c.r = connections[grid[cur.y][cur.x+1]].l;

	char options[7] = {0};
	int found = find_pieces(c, options);

	for (int i = 0; i < found; ++i) {
		//printf("Speculating %d,%d = %c (%s)\n", cur.x,cur.y, options[i], options);

		char (*grid2)[GRID_SIZE] = malloc(GRID_SIZE * GRID_SIZE);
		memcpy(grid2, grid, GRID_SIZE * GRID_SIZE);

		uint8_t (*connected2)[GRID_SIZE] = malloc(GRID_SIZE * GRID_SIZE);
		memcpy(connected2, connected, GRID_SIZE * GRID_SIZE);

		Cursor cur2 = cur;

		grid2[cur2.y][cur2.x] = options[i];
		connected2[cur2.y][cur2.x] = 1;

		bool ok = turn(grid2, &cur2);
		assert(ok);

		if (connected2[cur2.y + cur2.dy][cur2.x + cur2.dx]) {
			printf("Speculating loop %d/%d\n", len, total_pieces);
		}

		bool ret = solve2(grid2, connected2, cur2, curb, total_pieces, len + 1);

		if (ret) {
			memcpy(grid, grid2, GRID_SIZE * GRID_SIZE);
			memcpy(connected, connected2, GRID_SIZE * GRID_SIZE);
		}
		free(grid2);
		free(connected2);
		if (ret) {
			return true;
		}
	}

	//static int ctr;
	//int step = ctr++;

	////uint16_t (*cycle_grid)[GRID_SIZE] = calloc(GRID_SIZE * GRID_SIZE, sizeof(uint16_t));
	////int endx = 0, endy = 0;
	////int max_cycle = fill_cycle_grid(grid, cycle_grid, &endx, &endy);
	//if (1 || step % 10000 == 0) {
	//	print_grid(grid);
	//	print_connected(grid, connected);
	//}
	/*
	if (max_cycle == total_pieces) {
		// A complete cycle
		free(cycle_grid);
		return true;
	}
	if (max_cycle != 0) {
		// An incomplete cycle
		free(cycle_grid);
		printf("Incomplete cycle %d/%d\n", max_cycle, total_pieces);
		return false;
	}
	free(cycle_grid);
	assert(endx && endy);

	//for (int n = 2; n <= 6; ++n) {
	//	// Find a position with n possible pieces

	//	for (int y = 1; y < GRID_SIZE - 1; ++y) {
	//		for (int x = 1; x < GRID_SIZE - 1; ++x) {
	int x = endx, y = endy;

	if (grid[y][x] != '.') {
		assert(0);
		//continue;
	}

	struct Connections c;
	c.u = connections[grid[y-1][x]].d;
	c.d = connections[grid[y+1][x]].u;
	c.l = connections[grid[y][x-1]].r;
	c.r = connections[grid[y][x+1]].l;

	char options[6];
	int found = find_pieces(c, options);
	//if (found == n)
	{
		// Try every option

		for (int i = 0; i < found; ++i) {
			char (*grid2)[GRID_SIZE] = malloc(GRID_SIZE * GRID_SIZE);
			memcpy(grid2, grid, GRID_SIZE * GRID_SIZE);

			grid2[y][x] = options[i];

			//int cyc = cycle_length(grid2, x, y, NULL, 0, NULL, NULL);
			//if (cyc && cyc != total_pieces) {
			//	//printf("Created cycle %d @%d,%d (%d)\n", cycle_length(grid2, x, y), x,y, total_pieces);
			//	// Created a cycle but it's not the whole grid
			//	free(grid2);
			//	return false;
			//}
			//printf("Trying %d,%d = %c...\n", x, y, options[i]);

			//printf("[%d] Trying %d,%d = %c...\n", step, x, y, options[i]);

			//if (step % 10000 == 0) print_grid(grid2);

			if (solve(grid2)) {
				// Return the solution we found
				memcpy(grid, grid2, GRID_SIZE * GRID_SIZE);
				free(grid2);
				return true;
			}

			//printf("[%d] Failed\n", step);

			free(grid2);
		}
		//		}
		//	}
		//}
	}
	*/

	return false;
}

bool solve(char grid[GRID_SIZE][GRID_SIZE]) {
	int total_pieces = 0;
	for (int y = 1; y < GRID_SIZE - 1; ++y) {
		for (int x = 1; x < GRID_SIZE - 1; ++x) {
			if (grid[y][x] != '#') {
				++total_pieces;
			}
		}
	}

	uint8_t connected[GRID_SIZE][GRID_SIZE] = {0};
	connected[1][1] = 1;

	Cursor cura = {0};
	cura.x = 1;
	cura.y = 1;
	cura.dx = 1;
	cura.dy = 0;
	Cursor curb = {0};
	curb.x = 1;
	curb.y = 1;
	curb.dx = 0;
	curb.dy = 1;
	return solve2(grid, connected, cura, curb, total_pieces, 0);
}

/*
bool solve(char grid[GRID_SIZE][GRID_SIZE]) {
	int total_pieces = 0;
	for (int y = 1; y < GRID_SIZE - 1; ++y) {
		for (int x = 1; x < GRID_SIZE - 1; ++x) {
			if (grid[y][x] != '#') {
				++total_pieces;
			}
		}
	}

	// Fill in any squares we're definite about
	bool dirty;
	do {
		bool complete = true;
		dirty = false;
		for (int y = 1; y < GRID_SIZE - 1; ++y) {
			for (int x = 1; x < GRID_SIZE - 1; ++x) {
				if (grid[y][x] != '.') {
					continue;
				}
				complete = false;

				struct Connections c;
				c.u = connections[grid[y-1][x]].d;
				c.d = connections[grid[y+1][x]].u;
				c.l = connections[grid[y][x-1]].r;
				c.r = connections[grid[y][x+1]].l;

				char options[6];
				int found = find_pieces(c, options);
				//if (x == 5 && y == 2) {
				//	print_grid(grid);
				//	printf("# %d\n", found);
				//}
				if (found == 0) {
					// This cannot be a valid solution
					return false;
				}
				if (found == 1) {
					//printf("Resolving %d,%d = %c\n", x, y, options[0]);
					grid[y][x] = options[0];

					int cyc = cycle_length(grid, x, y, NULL, 0, NULL, NULL);
					if (cyc && cyc != total_pieces) {
						return false;
					}

					dirty = true;
				}
			}
		}

		if (complete) {
			// TODO: check for complete cycle
			return true;
		}
	} while (dirty);

	static int ctr;
	int step = ctr++;

	uint16_t (*cycle_grid)[GRID_SIZE] = calloc(GRID_SIZE * GRID_SIZE, sizeof(uint16_t));
	int endx = 0, endy = 0;
	int max_cycle = fill_cycle_grid(grid, cycle_grid, &endx, &endy);
	if (step % 10000 == 0) {
		print_grid(grid);
		print_cycle_grid(grid, cycle_grid);
	}
	if (max_cycle == total_pieces) {
		// A complete cycle
		free(cycle_grid);
		return true;
	}
	if (max_cycle != 0) {
		// An incomplete cycle
		free(cycle_grid);
		printf("Incomplete cycle %d/%d\n", max_cycle, total_pieces);
		return false;
	}
	free(cycle_grid);
	assert(endx && endy);

	//for (int n = 2; n <= 6; ++n) {
	//	// Find a position with n possible pieces

	//	for (int y = 1; y < GRID_SIZE - 1; ++y) {
	//		for (int x = 1; x < GRID_SIZE - 1; ++x) {
				int x = endx, y = endy;

				if (grid[y][x] != '.') {
					assert(0);
					//continue;
				}

				struct Connections c;
				c.u = connections[grid[y-1][x]].d;
				c.d = connections[grid[y+1][x]].u;
				c.l = connections[grid[y][x-1]].r;
				c.r = connections[grid[y][x+1]].l;

				char options[6];
				int found = find_pieces(c, options);
				//if (found == n)
				{
					// Try every option

					for (int i = 0; i < found; ++i) {
						char (*grid2)[GRID_SIZE] = malloc(GRID_SIZE * GRID_SIZE);
						memcpy(grid2, grid, GRID_SIZE * GRID_SIZE);

						grid2[y][x] = options[i];

						//int cyc = cycle_length(grid2, x, y, NULL, 0, NULL, NULL);
						//if (cyc && cyc != total_pieces) {
						//	//printf("Created cycle %d @%d,%d (%d)\n", cycle_length(grid2, x, y), x,y, total_pieces);
						//	// Created a cycle but it's not the whole grid
						//	free(grid2);
						//	return false;
						//}
						//printf("Trying %d,%d = %c...\n", x, y, options[i]);

						//printf("[%d] Trying %d,%d = %c...\n", step, x, y, options[i]);

						//if (step % 10000 == 0) print_grid(grid2);

						if (solve(grid2)) {
							// Return the solution we found
							memcpy(grid, grid2, GRID_SIZE * GRID_SIZE);
							free(grid2);
							return true;
						}

						//printf("[%d] Failed\n", step);

						free(grid2);
					}
		//		}
		//	}
		//}
	}

	return false;
}
*/

void run(const char *title, const char *filename) {
	const char *input = slurp(filename);

	char grid[GRID_SIZE][GRID_SIZE];
	memset(grid, '#', sizeof(grid));

	int x = 1, y = 1, w = 0, h = 0;
	for (const char *p = input; *p; ++p) {
		switch (*p) {
		case '\r': break;
		case '\n':
			x = 1;
			y += 1;
			h = y; break;
		case '.': case '#':
		case '|': case '-': case 'F': case '7': case 'L': case 'J':
			grid[y][x++] = *p;
			w = x > w ? x : w;
			break;
		default: assert(0);
		}
	}

	while (deduce(grid)) {}

	if (0) {
		for (int y = 1; y < h; ++y) {
			for (int x = 1; x < w; ++x) {
				printf("%c", grid[y][x]);
			}
			printf("\n");
		}
	}

	int64_t cost = 0;
	for (int y = 1; y < h; ++y) {
		for (int x = 1; x < w; ++x) {
			cost += (int64_t)costs[grid[y][x]] * (y + (x - 1) * 1000);
		}
	}

	printf("Part 1: %s: %ld\n", title, cost);

	// For part 2: Try to solve with backtracking:
	// 
	// Find one of the most constrained pieces (with ~2 options).
	// Speculatively assign one value, and recursively try to solve.
	// If a piece has 0 options, or if we make a loop that doesn't cover the whole board,
	// backtrack.

	if (0) {
		print_grid(grid);
	}

	bool solved = solve(grid);
	printf("Solved: %d\n", solved);

	if (1) {
		print_grid(grid);
		//for (int y = 1; y < h; ++y) {
		//	for (int x = 1; x < w; ++x) {
		//		printf("%c", grid[y][x]);
		//	}
		//	printf("\n");
		//}
	}

	cost = 0;
	for (int y = 1; y < h; ++y) {
		for (int x = 1; x < w; ++x) {
			cost += (int64_t)costs[grid[y][x]] * (y + (x - 1) * 1000);
		}
	}

	printf("Part 2: %s: %zd\n", title, (size_t)cost);
}

int main() {
	//run("example1", "example1.txt");
	//run("example2", "example2.txt");
	run("example3", "example3.txt");
	run("input", "input.txt");
}