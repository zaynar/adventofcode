#include <stdio.h>
#include <assert.h>
#include <stdbool.h>

#define MAX_NODES 2048
#define MAX_EDGES 4

typedef struct Node {
	int edges[MAX_EDGES];
	int distance;
	int diagonal;
	int pos[2];
} Node;

typedef struct State {
	Node nodes[MAX_NODES];
} State;

void add_edge(State *state, unsigned int src, unsigned int dst) {
	assert(src < MAX_NODES);
	assert(dst < MAX_NODES);

	size_t i;
	for (i = 0; state->nodes[src].edges[i] != 0; ++i) {
		if (state->nodes[src].edges[i] == dst) {
			return;
		}
	}
	assert(i < MAX_EDGES);
	state->nodes[src].edges[i] = dst;
}

void remove_edge(State *state, unsigned int src, unsigned int dst) {
	assert(src < MAX_NODES);
	assert(dst < MAX_NODES);

	for (size_t i = 0; i < MAX_EDGES; ++i) {
		if (state->nodes[src].edges[i] == dst) {
			state->nodes[src].edges[i] = 0;
			return;
		}
	}
}

size_t count(State *state) {
	size_t ret = 0;

	for (size_t i = 0; i < MAX_NODES; ++i) {
		size_t n = 0;
		for (size_t j = 0; j < MAX_EDGES; ++j) {
			if (state->nodes[i].edges[j]) {
				++n;
			}
		}
		if (n) {
			ret += 1;
		}
	}

	return ret;
}

int trim(State *orig, State *state, int distance) {
	State tmp = *state;
	int ret = 0;

	for (int i = 0; i < MAX_NODES; ++i) {
		size_t n = 0;
		for (size_t j = 0; j < MAX_EDGES; ++j) {
			if (state->nodes[i].edges[j]) {
				++n;
			}
		}

		if (n == 4) {
			ret = i;
		}

		// Delete any node that doesn't have 4 neighbours
		if (n != 0 && n != 4) {
			for (size_t j = 0; j < MAX_EDGES; ++j) {
				remove_edge(&tmp, i, state->nodes[i].edges[j]);
				remove_edge(&tmp, state->nodes[i].edges[j], i);
			}
			orig->nodes[i].distance = distance;
			orig->nodes[i].diagonal = (n == 2);
		}
	}

	*state = tmp;

	return ret;
}

void compute_edge_pos(State *state, int coord, int val, int p) {
	state->nodes[p].pos[coord] = val;
	if (state->nodes[p].diagonal) {
		return;
	}

	for (int j = 0; j < MAX_EDGES; ++j) {
		int q = state->nodes[p].edges[j];
		if (state->nodes[p].distance == state->nodes[q].distance && state->nodes[q].pos[coord] == 0) {
			compute_edge_pos(state, coord, val, q);
		}
	}
}

void compute_pos(State *state, int mid) {
	// Pick one of the outermost diagonals (i.e. original corners)
	// Set it to (1,1)
	// It has 2 neighbours (at same distance): floodfill one way with x=1, the other with y=1
	// Then propagate through the rest of the grid

	int corner = 0;
	for (int i = 0; i < MAX_NODES; ++i) {
		if (state->nodes[i].distance == 1 && state->nodes[i].diagonal) {
			corner = i;
			break;
		}
	}
	assert(corner);

	state->nodes[corner].pos[0] = 1;
	state->nodes[corner].pos[1] = 1;
	int coord = 0;
	for (int j = 0; j < MAX_EDGES; ++j) {
		int p = state->nodes[corner].edges[j];
		if (p) {
			assert(coord < 2);
			compute_edge_pos(state, coord, state->nodes[corner].pos[coord], p);
			coord++;
		}
	}

	bool changed;
	do {
		changed = false;
		State old = *state;
		for (int i = 0; i < MAX_NODES; ++i) {
			for (int coord = 0; coord < 2; ++coord) {
				if (state->nodes[i].pos[coord] == 0) {
					int pos = 0;
					for (int j = 0; j < MAX_EDGES; ++j) {
						Node *n = &old.nodes[state->nodes[i].edges[j]];
						if (n->pos[coord]) {
							pos = n->pos[coord] + 1;
						}
					}
					if (pos) {
						state->nodes[i].pos[coord] = pos;
						changed = true;
					}
				}
			}
		}
	} while (changed);
}

void print_state(State *state) {
	size_t hist[MAX_EDGES + 1] = {0};

	for (int i = 0; i < MAX_NODES; ++i) {
		size_t n = 0;
		for (size_t j = 0; j < MAX_EDGES; ++j) {
			if (state->nodes[i].edges[j]) {
				++n;
			}
		}
		++hist[n];

		if (n) {
			printf("%d: (%d,%d) %d", i, state->nodes[i].pos[0], state->nodes[i].pos[1], state->nodes[i].distance);
			size_t n = 0;
			for (size_t j = 0; j < MAX_EDGES; ++j) {
				if (state->nodes[i].edges[j]) {
					printf(" %d", state->nodes[i].edges[j]);
				}
			}
			printf("\n");
		}
	}

	for (size_t j = 0; j < MAX_EDGES + 1; ++j) {
		printf("# %zd edges: %zd\n", j, hist[j]);
	}
}

void run(const char *title, const char *filename, int coords[3][2], int target) {
	State state = {0};

	FILE *f = fopen(filename, "r");
	assert(f);

	unsigned int src, dst;
	while (fscanf_s(f, "%u-%u", &src, &dst) == 2) {
		add_edge(&state, src, dst);
		add_edge(&state, dst, src);

		while (fscanf_s(f, ",%u", &dst) == 1) {
			add_edge(&state, src, dst);
			add_edge(&state, dst, src);
		}
	}

	fclose(f);

	int part1 = 0;
	State tmp = state;
	int distance;
	for (distance = 1; count(&tmp); ++distance) {
		part1 = trim(&state, &tmp, distance);
	}
	state.nodes[part1].distance = distance;
	printf("Part 1: %s: %d\n", title, part1);

	compute_pos(&state, part1);

	//print_state(&state);

	for (int flipx = 0; flipx <= 1; ++flipx) {
		for (int flipy = 0; flipy <= 1; ++flipy) {
			for (int transpose = 0; transpose <= 1; ++transpose) {
#define XFM_X(n) (state.nodes[n].pos[(transpose ? 1 : 0)] * (flipx ? -1 : 1))
#define XFM_Y(n) (state.nodes[n].pos[(transpose ? 0 : 1)] * (flipy ? -1 : 1))
				int dx = coords[0][0] - XFM_X(1);
				int dy = coords[0][1] - XFM_Y(1);
				if (XFM_X(2) + dx == coords[1][0] && XFM_Y(2) + dy == coords[1][1]) {
					printf("Part 2: %s: %d,%d\n", title, XFM_X(target) + dx, XFM_Y(target) + dy);
				}
			}
		}
	}
}

int main() {
	int coords0[][2] = {{11,20},{10,22},{12,20}};
	int coords1[][2] = {{47,30},{29,59},{56,35}};
	run("example", "example.txt", coords0, 7);
	run("input", "input.txt", coords1, 2026);
}