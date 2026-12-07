#define _CRT_SECURE_NO_WARNINGS

#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include <malloc.h>

#define NAME_LEN 8
#define MAX_SYMBOLS 1024
#define MAX_RULES 1024
#define MAX_EQNS (MAX_SYMBOLS * 64)

// p_result = (x,y) + p_0 * term[0] + ...
typedef struct Eqn {
	int result;
	int pad;
	double x, y;
	double term[MAX_SYMBOLS];
} Eqn;

typedef struct Loc {
	bool resolved;
	double x, y;
} Loc;

typedef struct Symbols {
	int length;
	char names[MAX_SYMBOLS][NAME_LEN];
} Symbols;

int add_symbol(Symbols *symbols, const char *name) {
	for (int i = 0; i < symbols->length; ++i) {
		if (strcmp(name, symbols->names[i]) == 0) {
			return i;
		}
	}
	assert(symbols->length < MAX_SYMBOLS);
	strncpy(symbols->names[symbols->length], name, NAME_LEN);
	return symbols->length++;
}

int eqn_size(Eqn *eqn) {
	int size = 0;
	for (int j = 0; j < MAX_SYMBOLS; ++j) {
		if (eqn->term[j] != 0) {
			++size;
		}
	}
	return size;
}

int eqn_cmp(Eqn *a, Eqn *b) {
	int na = 0;
	int nb = 0;
	int lex = 0;
	for (int j = 0; j < MAX_SYMBOLS; ++j) {
		if (a->term[j] != 0) {
			++na;
		}
		if (b->term[j] != 0) {
			++nb;
		}
		if (lex == 0 && a->term[j] && !b->term[j]) {
			lex = -1;
		} else if (lex == 0 && !a->term[j] && b->term[j]) {
			lex = 1;
		}
	}
	if (na < nb) return -1;
	if (na > nb) return 1;
	if (lex) return lex;
	if (a->result < b->result) return -1;
	if (a->result > b->result) return 1;
	return 0;
}


bool eqn_trivial(Eqn *eqn) {
	bool trivial = true;
	for (int j = 0; j < MAX_SYMBOLS; ++j) {
		if (j != eqn->result && eqn->term[j] != 0) {
			trivial = false;
		} else if (j == eqn->result && eqn->term[j] != 1) {
			trivial = false;
		}
	}
	return trivial;
}

void print_eqn(Symbols *symbols, Loc *locs, Eqn *eqn) {
	printf("%s%s = (%g,%g)", symbols->names[eqn->result], locs[eqn->result].resolved ? "!" : "?",
		eqn->x, eqn->y);
	for (int j = 0; j < MAX_SYMBOLS; ++j) {
		if (eqn->term[j]) {
			printf(" + %g %s%s", eqn->term[j], symbols->names[j], locs[j].resolved ? "!" : "?");
		}
	}
	printf("\n");
}

void simplify(Symbols *symbols, Eqn *eqns, int *eqns_length, Loc *locs) {
	// Dedup
	for (int i = 0; i < *eqns_length; ++i) {
		if (eqn_trivial(&eqns[i])) {
			//assert(0);
			if (i < *eqns_length - 1) {
				memcpy(&eqns[i], &eqns[*eqns_length - 1], sizeof(Eqn));
			}
			*eqns_length -= 1;
			--i;
		}

		for (int j = i + 1; j < *eqns_length; ++j) {
			if (memcmp(&eqns[i], &eqns[j], sizeof(Eqn)) == 0) {
				if (j < *eqns_length - 1) {
					memcpy(&eqns[j], &eqns[*eqns_length - 1], sizeof(Eqn));
				}
				*eqns_length -= 1;
				--j;
			}
		}
	}

	for (int i = 0; i < *eqns_length; ++i) {
		for (int j = 0; j < MAX_SYMBOLS; ++j) {
			if (eqns[i].term[j] != 0 && locs[j].resolved) {
				eqns[i].x += eqns[i].term[j] * locs[j].x;
				eqns[i].y += eqns[i].term[j] * locs[j].y;
				eqns[i].term[j] = 0;
			}

			//if (fabs(eqns[i].term[j]) < 1e-5) {
			//	eqns[i].term[j] = 0;
			//}
		}

		if (eqns[i].term[eqns[i].result] != 0 && eqns[i].term[eqns[i].result] != 1) {
			//    r = xy + nr + terms
			// => (1-n)r = xy + terms
			// => r = xy/(1-n) + terms/(1-n)
			double factor = 1.0 / (1.0 - eqns[i].term[eqns[i].result]);
			eqns[i].term[eqns[i].result] = 0;
			eqns[i].x *= factor;
			eqns[i].y *= factor;
			for (int j = 0; j < MAX_SYMBOLS; ++j) {
				eqns[i].term[j] *= factor;
			}
		}

		// Try substituting simpler expressions
		int size = eqn_size(&eqns[i]);
		for (int j = 0; j < *eqns_length; ++j) {
			int r = eqns[j].result;
			//if (eqns[i].term[r] && eqns[j].term[eqns[i].result] == 0 && eqn_size(&eqns[j]) <= size) {
			if (eqns[i].term[r] && eqns[j].term[eqns[i].result] != 1 && eqn_size(&eqns[j]) <= size) {

				Eqn new = eqns[i];
				double factor = eqns[i].term[r];
				new.term[r] = 0;
				new.x += factor * eqns[j].x;
				new.y += factor * eqns[j].y;

				for (int k = 0; k < MAX_SYMBOLS; ++k) {
					new.term[k] += factor * eqns[j].term[k];
				}

				bool dup = false;
				for (int k = 0; k < *eqns_length; ++k) {
					if (memcmp(&new, &eqns[k], sizeof(Eqn)) == 0) {
						dup = true;
						break;
					}
				}

				//eqns[i] = new;
				//if (!dup && !locs[new.result].resolved && eqn_size(&new) < size && !eqn_trivial(&new)) {
				if (!dup && !locs[new.result].resolved && !eqn_trivial(&new) && eqn_cmp(&new, &eqns[i]) < 0) {
					if (1) {
						printf("SUBST: ");
						print_eqn(symbols, locs, &eqns[i]);
						printf(" + ");
						print_eqn(symbols, locs, &eqns[j]);
						printf(" -> ");
						print_eqn(symbols, locs, &new);
					}

					assert(*eqns_length < MAX_EQNS);
					eqns[(*eqns_length)++] = new;
					//printf("add %d\n", new.result);
					//print_eqn(symbols, locs, &new);
					break;
				}
			}
		}

		if (!locs[eqns[i].result].resolved) {
			if (eqn_size(&eqns[i]) == 0 && !eqn_trivial(&eqns[i])) {
				Loc *loc = &locs[eqns[i].result];
				loc->resolved = true;
				loc->x = (int)round(eqns[i].x);
				loc->y = (int)round(eqns[i].y);
			}
		}

		if (locs[eqns[i].result].resolved) {
			//printf("resolve %d\n", eqns[i].result);
			memcpy(&eqns[i], &eqns[*eqns_length - 1], sizeof(Eqn));
			--*eqns_length;
			--i;
		}
	}
}

void run(const char *title, const char *filename) {
	Symbols symbols = {0};

	add_symbol(&symbols, "null");

	FILE *f = fopen(filename, "r");
	assert(f);

	Loc locs[MAX_SYMBOLS] = {0};
	Eqn *eqns = calloc(MAX_EQNS, sizeof(Eqn));
	assert(eqns);
	int eqns_length = 0;

	while (true) {
		char name[NAME_LEN];
		char a[NAME_LEN], b[NAME_LEN];

		if (fscanf(f, "%s is ", name) != 1) {
			break;
		}

		int x, y;
		if (fscanf(f, "at %d,%d", &x, &y) == 2) {
			Eqn eqn = {0};
			eqn.result = add_symbol(&symbols, name);
			eqn.x = x;
			eqn.y = y;
			eqns[eqns_length++] = eqn;
		} else if (fscanf(f, "between %s and %s", a, b) == 2) {
			// name = (a+b)/2
			// a = 2*name - b
			// b = 2*name - a
			Eqn eqn = {0};
			eqn.result = add_symbol(&symbols, name);
			eqn.term[add_symbol(&symbols, a)] = 0.5;
			eqn.term[add_symbol(&symbols, b)] = 0.5;
			eqns[eqns_length++] = eqn;

			memset(&eqn, 0, sizeof(eqn));
			eqn.result = add_symbol(&symbols, a);
			eqn.term[add_symbol(&symbols, name)] = 2;
			eqn.term[add_symbol(&symbols, b)] = -1;
			eqns[eqns_length++] = eqn;

			memset(&eqn, 0, sizeof(eqn));
			eqn.result = add_symbol(&symbols, b);
			eqn.term[add_symbol(&symbols, name)] = 2;
			eqn.term[add_symbol(&symbols, a)] = -1;
			eqns[eqns_length++] = eqn;
		} else if (fscanf(f, "%d,%d from %s", &x, &y, a) == 3) {
			// name = xy + a
			// a = name - xy
			Eqn eqn = {0};
			eqn.result = add_symbol(&symbols, name);
			eqn.x = x;
			eqn.y = y;
			eqn.term[add_symbol(&symbols, a)] = 1.0;
			eqns[eqns_length++] = eqn;

			memset(&eqn, 0, sizeof(eqn));
			eqn.result = add_symbol(&symbols, a);
			eqn.x = -x;
			eqn.y = -y;
			eqn.term[add_symbol(&symbols, name)] = 1.0;
			eqns[eqns_length++] = eqn;
		} else {
			assert(0);
		}

		assert(eqns_length < MAX_EQNS - 4);
	}

	fclose(f);

	for (int k = 0; k < 32; ++k) {
		int count = 0;
		for (int i = 0; i < MAX_SYMBOLS; ++i) {
			if (locs[i].resolved) {
				++count;
			}
		}
		printf("Eqns: %d. Resolved: %d\n", eqns_length, count);

		simplify(&symbols, eqns, &eqns_length, locs);
	}

	for (int i = 0; i < eqns_length; ++i) {
		print_eqn(&symbols, locs, &eqns[i]);
	}

	print_graph(&symbols, locs, eqns, eqns_length);

	int cross = add_symbol(&symbols, "X");
	printf("Part 2: %s: (%d) %g,%g\n", title, locs[cross].resolved, locs[cross].x, locs[cross].y);
}

int main() {
	//run("example", "example.txt");
	run("input", "input.txt");
}