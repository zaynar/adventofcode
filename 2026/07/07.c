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

typedef struct Rule {
	int name;
	enum { UNDEF=0, AT, FROM, BETWEEN } op;
	int x, y;
	int a, b; // if BETWEEN, then a<=b
} Rule;

typedef struct Loc {
	bool resolved;
	int x, y;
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

void verify(Symbols *syms, Loc *locs, Rule *rule) {
	Loc *loc = &locs[rule->name];

	if (!loc->resolved) {
		return;
	}

	//printf("Resolve %s...\n", syms->names[name]);

	switch (rule->op) {
	case AT: {
		assert(loc->x == rule->x);
		assert(loc->y == rule->y);
		break;
	}
	case FROM: {
		if (locs[rule->a].resolved) {
			assert(loc->x == rule->x + locs[rule->a].x);
			assert(loc->y == rule->y + locs[rule->a].y);
		}
		break;
	}
	case BETWEEN: {
		assert(rule->a <= rule->b);
		if (locs[rule->a].resolved && locs[rule->b].resolved) {
			assert(loc->x == (locs[rule->a].x + locs[rule->b].x) / 2);
			assert(loc->y == (locs[rule->a].y + locs[rule->b].y) / 2);
		}
		break;
	}
	}

	//printf("%s = %d,%d\n", syms->names[name], loc->pos.x, loc->pos.y);
}

void rename_rule(Rule *rules, Loc *locs, int a, int b) {
	int from = a > b ? a : b;
	int to = a > b ? b : a;

	assert(a && b);

	if (locs[a].resolved && locs[b].resolved) {
		assert(locs[a].x == locs[b].x);
		assert(locs[a].y == locs[b].y);
	} else if (locs[a].resolved) {
		locs[b] = locs[a];
	} else if (locs[b].resolved) {
		locs[a] = locs[b];
	}

	for (int i = 0; i < MAX_RULES; ++i) {
		if (rules[i].name == from) {
			rules[i].name = to;
		}
		if (rules[i].a == from) {
			rules[i].a = to;
		}
		if (rules[i].b == from) {
			rules[i].b = to;
		}

		if (rules[i].op == BETWEEN && rules[i].a > rules[i].b) {
			int t = rules[i].a;
			rules[i].a = rules[i].b;
			rules[i].b = t;
		}
	}
}

void resolve(Symbols *syms, Loc *locs, Rule *rule) {
	Loc *loc = &locs[rule->name];

	//printf("Resolve %s...\n", syms->names[name]);

	switch (rule->op) {
	case AT: {
		loc->resolved = true;
		loc->x = rule->x;
		loc->y = rule->y;
		break;
	}
	case FROM: {
		if (strcmp(syms->names[rule->name], "FQK") == 0) {
			printf("...\n");
		}
		if (!loc->resolved && locs[rule->a].resolved) {
			loc->resolved = true;
			loc->x = rule->x + locs[rule->a].x;
			loc->y = rule->y + locs[rule->a].y;
		} else if (loc->resolved && !locs[rule->a].resolved) {
			locs[rule->a].resolved = true;
			locs[rule->a].x = loc->x - rule->x;
			locs[rule->a].y = loc->y - rule->y;
		}
		break;
	}
	case BETWEEN: {
		if (!loc->resolved && locs[rule->a].resolved && locs[rule->b].resolved) {
			loc->resolved = true;
			loc->x = (locs[rule->a].x + locs[rule->b].x) / 2;
			loc->y = (locs[rule->a].y + locs[rule->b].y) / 2;
		} else if (loc->resolved && !locs[rule->a].resolved && locs[rule->b].resolved) {
			locs[rule->a].resolved = true;
			locs[rule->a].x = loc->x * 2 - locs[rule->b].x;
			locs[rule->a].y = loc->y * 2 - locs[rule->b].y;
		} else if (loc->resolved && locs[rule->a].resolved && !locs[rule->b].resolved) {
			locs[rule->b].resolved = true;
			locs[rule->b].x = loc->x * 2 - locs[rule->a].x;
			locs[rule->b].y = loc->y * 2 - locs[rule->a].y;
		}
		break;
	}
	}

	//printf("%s = %d,%d\n", syms->names[name], loc->pos.x, loc->pos.y);
}

void resolve3(Symbols *syms, Loc *locs, Rule *rules, Rule *rule0, Rule *rule1) {

	// If N0 between A,B, and N1 between A,B, then N0=N1
	// 
	// If N between A,B, and also between A,C (or C,A), then B=C

	if (rule0->op == BETWEEN && rule1->op == BETWEEN &&
		rule0->a == rule1->a && rule0->b == rule1->b) {
		rename_rule(rules, locs, rule0->a, rule0->b);
	}

	// If N between A,A, then N=A
	if (rule0->op == BETWEEN &&
		rule0->a == rule0->b && rule0->name != rule0->a) {
		rename_rule(rules, locs, rule0->name, rule0->a);
	}

	if (rule0->op == BETWEEN && rule1->op == BETWEEN && rule0->name == rule1->name) {
		if (rule0->a == rule1->a) {
			rename_rule(rules, locs, rule0->b, rule1->b);
		} else if (rule0->b == rule1->b) {
			rename_rule(rules, locs, rule0->a, rule1->a);
		} else if (rule0->a == rule1->b) {
			rename_rule(rules, locs, rule0->b, rule1->a);
		} else if (rule0->b == rule1->a) {
			rename_rule(rules, locs, rule0->a, rule1->b);
		}
	}

	if (rule0->op == FROM && rule1->op == FROM &&
		rule0->x == rule1->x && rule0->y == rule1->y &&
		rule0->a == rule1->a) {
		rename_rule(rules, locs, rule0->name, rule1->name);
	}

	if (rule0->op == FROM && rule1->op == FROM &&
		rule0->x == rule1->x && rule0->y == rule1->y &&
		rule0->a != rule1->a) {
		rename_rule(rules, locs, rule0->a, rule1->a);
	}

	//printf("%s = %d,%d\n", syms->names[name], loc->pos.x, loc->pos.y);
}

void resolve2(Symbols *syms, Loc *locs, Rule *rule0, Rule *rule1) {

	// If N0 between A,B, and N1 between A,B, then N0=N1
	// 
	// If N between A,B, and also between A,C (or C,A), then B=C

	if (rule0->op == BETWEEN && rule1->op == BETWEEN &&
		rule0->a == rule1->a && rule0->b == rule1->b) {
		if (!locs[rule0->name].resolved && locs[rule1->name].resolved) {
			locs[rule0->name] = locs[rule1->name];
		} else if (locs[rule0->name].resolved && !locs[rule1->name].resolved) {
			locs[rule1->name] = locs[rule0->name];
		}
	}

	if (rule0->op == BETWEEN && rule1->op == BETWEEN && rule0->name == rule1->name) {
		if (rule0->a == rule1->a) {
			if (!locs[rule0->b].resolved && locs[rule1->b].resolved) {
				locs[rule0->b] = locs[rule1->b];
			} else if (locs[rule0->b].resolved && !locs[rule1->b].resolved) {
				locs[rule1->b] = locs[rule0->b];
			}
		} else if (rule0->b == rule1->b) {
			if (!locs[rule0->a].resolved && locs[rule1->a].resolved) {
				locs[rule0->a] = locs[rule1->a];
			} else if (locs[rule0->a].resolved && !locs[rule1->a].resolved) {
				locs[rule1->a] = locs[rule0->a];
			}
		} else if (rule0->a == rule1->b) {
			if (!locs[rule0->b].resolved && locs[rule1->a].resolved) {
				locs[rule0->b] = locs[rule1->a];
			} else if (locs[rule0->a].resolved && !locs[rule1->a].resolved) {
				locs[rule1->a] = locs[rule0->b];
			}
		} else if (rule0->b == rule1->a) {
			if (!locs[rule0->a].resolved && locs[rule1->b].resolved) {
				locs[rule0->a] = locs[rule1->b];
			} else if (locs[rule0->a].resolved && !locs[rule1->b].resolved) {
				locs[rule1->b] = locs[rule0->a];
			}
		}

	}

	//printf("%s = %d,%d\n", syms->names[name], loc->pos.x, loc->pos.y);
}

//void resolve(Symbols *syms, Loc *locs, int name) {
//	Loc *loc = &locs[name];
//
//	//printf("Resolve %s...\n", syms->names[name]);
//
//	if (loc->resolved) {
//		return;
//	}
//
//	switch (loc->pos.op) {
//	case AT: {
//		loc->resolved = true;
//		loc->x = loc->pos.x;
//		loc->y = loc->pos.y;
//		break;
//	}
//	case FROM: {
//		resolve(syms, locs, loc->pos.a);
//		loc->resolved = true;
//		loc->x = loc->pos.x + locs[loc->pos.a].x;
//		loc->y = loc->pos.y + locs[loc->pos.a].y;
//		break;
//	}
//	case BETWEEN: {
//		resolve(syms, locs, loc->pos.a);
//		resolve(syms, locs, loc->pos.b);
//		loc->resolved = true;
//		loc->x = (locs[loc->pos.a].x + locs[loc->pos.b].x) / 2;
//		loc->y = (locs[loc->pos.a].y + locs[loc->pos.b].y) / 2;
//		break;
//	}
//	}
//
//	//printf("%s = %d,%d\n", syms->names[name], loc->pos.x, loc->pos.y);
//}

//void back_resolve(Symbols *syms, Loc *locs, int name) {
//	Loc *loc = &locs[name];
//
//	//printf("Resolve %s...\n", syms->names[name]);
//
//	if (!loc->resolved) {
//		return;
//	}
//
//	switch (loc->pos.op) {
//	case AT: {
//		break;
//	}
//	case FROM: {
//		Loc *a = &locs[loc->pos.a];
//		if (!a->resolved) {
//			//printf("Back resolve %s -> %s\n", syms->names[loc->name], syms->names[loc->pos.a]);
//			a->resolved = true;
//			a->x = loc->x - loc->pos.x;
//			a->y = loc->y - loc->pos.y;
//		}
//		break;
//	}
//	case BETWEEN: {
//		Loc *a = &locs[loc->pos.a];
//		Loc *b = &locs[loc->pos.b];
//		if (!a->resolved && b->resolved) {
//			printf("Back resolve %s -> %s\n", syms->names[loc->name], syms->names[loc->pos.a]);
//			a->resolved = true;
//			// this = (a + b) / 2
//			// a = 2*this - b
//			a->x = 2 * loc->x - b->x;
//			a->y = 2 * loc->y - b->y;
//		} else if (!b->resolved && a->resolved) {
//			printf("Back resolve %s -> %s\n", syms->names[loc->name], syms->names[loc->pos.b]);
//			b->resolved = true;
//			b->x = 2 * loc->x - a->x;
//			b->y = 2 * loc->y - a->y;
//		}
//		break;
//	}
//	}
//
//	//printf("%s = %d,%d\n", syms->names[name], loc->pos.x, loc->pos.y);
//}


void run(const char *title, const char *filename) {
	Symbols symbols = {0};

	add_symbol(&symbols, "null");

	FILE *f = fopen(filename, "r");
	assert(f);

	Loc locs[MAX_SYMBOLS] = {0};
	Rule rules[MAX_RULES] = {0};
	int rules_length = 0;

	while (true) {
		char name[NAME_LEN];
		char a[NAME_LEN], b[NAME_LEN];

		if (fscanf(f, "%s is ", name) != 1) {
			break;
		}

		Rule rule = {0};
		rule.name = add_symbol(&symbols, name);

		if (fscanf(f, "at %d,%d", &rule.x, &rule.y) == 2) {
			rule.op = AT;
			//printf("%s=%d @ %d,%d\n", name, loc.name, rule.x, rule.y);
		} else if (fscanf(f, "between %s and %s", a, b) == 2) {
			rule.op = BETWEEN;
			rule.a = add_symbol(&symbols, a);
			rule.b = add_symbol(&symbols, b);
			if (rule.a > rule.b) {
				int t = rule.a;
				rule.a = rule.b;
				rule.b = t;
			}
			//printf("%s=%d @ %s=%d .. %s=%d\n", name, loc.name, a, rule.a, b, rule.b);
		} else if (fscanf(f, "%d,%d from %s", &rule.x, &rule.y, a) == 3) {
			rule.op = FROM;
			rule.a = add_symbol(&symbols, a);
			//printf("%s=%d @ %s %d,%d\n", name, loc.name, a, rule.x, rule.y);
		} else {
			assert(0);
		}

		assert(rules_length < MAX_RULES);
		rules[rules_length++] = rule;
	}

	fclose(f);

	for (int k = 0; k < 16; ++k) {
		for (int i = 0; i < rules_length; ++i) {
			resolve(&symbols, locs, &rules[i]);
		}

		for (int i = 0; i < rules_length; ++i) {
			verify(&symbols, locs, &rules[i]);
		}

		for (int i = 0; i < rules_length; ++i) {
			for (int j = 0; j < rules_length; ++j) {
				if (i != j) {
					resolve2(&symbols, locs, &rules[i], &rules[j]);
					resolve3(&symbols, locs, rules, &rules[i], &rules[j]);
				}
			}
		}

		for (int i = 0; i < rules_length; ++i) {
			verify(&symbols, locs, &rules[i]);
		}

		int count = 0;
		for (int i = 0; i < MAX_SYMBOLS; ++i) {
			if (locs[i].resolved) {
				++count;
			}
		}
		printf("Resolved: %d\n", count);
	}

	int shovel = add_symbol(&symbols, "SHOVEL");
	printf("Part 1: %s: (%d) %d,%d\n", title, locs[shovel].resolved, locs[shovel].x, locs[shovel].y);


	//for (int i = 0; i < MAX_SYMBOLS; ++i) {
	//	if (strlen(symbols.names[i])) {
	//		printf("%s: %d - %d,%d\n", symbols.names[i], locs[i].resolved, locs[i].x, locs[i].y);
	//	}
	//}

	for (int i = 0; i < rules_length; ++i) {
		bool res = locs[rules[i].name].resolved;
		if (rules[i].op == FROM) {
			res = res && locs[rules[i].a].resolved;
		} else if (rules[i].op == BETWEEN) {
			res = res && locs[rules[i].a].resolved && locs[rules[i].b].resolved;
		}
		if (!res)
		{
			switch (rules[i].op) {
			default: assert(0); break;
			case AT:
				printf("%s%s is at %d,%d\n",
					symbols.names[rules[i].name], locs[rules[i].name].resolved ? "" : "(?)",
					rules[i].x, rules[i].y
					);
				break;
			case FROM:
				printf("%s%s is %d,%d from %s%s\n",
					symbols.names[rules[i].name], locs[rules[i].name].resolved ? "" : "(?)",
					rules[i].x, rules[i].y,
					symbols.names[rules[i].a], locs[rules[i].a].resolved ? "" : "(?)"
					);
				break;
			case BETWEEN:
				printf("%s%s is between %s%s and %s%s\n",
					symbols.names[rules[i].name], locs[rules[i].name].resolved ? "" : "(?)",
					symbols.names[rules[i].a], locs[rules[i].a].resolved ? "" : "(?)",
					symbols.names[rules[i].b], locs[rules[i].b].resolved ? "" : "(?)"
				);
				break;
			}
		}
	}


	//for (int i = 0; i < MAX_SYMBOLS; ++i) {
	//	if (!locs[i].pos.op) {
	//		continue;
	//	}

	//	int x = locs[i].pos.x;
	//	int y = locs[i].pos.y;

	//	int cross = 0;
	//	for (int j = 0; j < MAX_SYMBOLS; ++j) {
	//		if (!locs[j].pos.op) {
	//			continue;
	//		}
	//		int dx = locs[j].pos.x - x;
	//		int dy = locs[j].pos.y - y;

	//		if (abs(dx) == abs(dy) && dx != 0) {
	//			++cross;
	//		}

	//		//if (abs(dx) == 1 && abs(dy) == 1) {
	//		//	cross |= 1 << ((dx > 0 ? 1 : 0) + (dy > 0 ? 2 : 0));
	//		//}
	//	}

	//	if (cross > 5) {
	//		printf("Part 2: %s: %d: %s: %d,%d\n", title, cross, symbols.names[locs[i].name], x, y);
	//	}
	//}

	int img_w = 2048;
	int img_h = 2048;

	//int img_x = 4096;
	//int img_y = 4096;
	//int img_scale = 32;

	//int img_x = 0;
	//int img_y = 0;
	//int img_scale = 1;

	int img_x = 11000;
	int img_y = 13000;
	int img_scale = 8;

	uint8_t *img_data = calloc(img_w * img_h, 1);

	//int count = 0;
	for (int i = 0; i < MAX_SYMBOLS; ++i) {
		if (locs[i].resolved) {
			//printf("%d,%d\n", locs[i].x, locs[i].y);
			//++count;

			int x = (locs[i].x - img_x) / img_scale + img_w / 2;
			int y = (locs[i].y - img_y) / img_scale + img_h / 2;
			if (x >= 0 && x < img_w && y >= 0 && y < img_w) {
				img_data[x + y * img_w] = 0xff;
			}
		}
	}

	//printf("Resolved: %d\n", count);

	FILE *img = fopen("map.pgm", "w");
	fprintf(img, "P5\n%d %d\n255\n", img_w, img_h);
	fwrite(img_data, 1, img_w * img_h, img);
	fclose(img);
}

int main() {
	//run("example", "example.txt");
	run("input", "input.txt");
}