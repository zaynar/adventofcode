#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>

#include "heap.h"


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


#define MAX_BUTTONS 16

enum Op {
	UNDEFINED = 0,
	APPEND,
	MUL,
	DIV,
	SUBST,
	OCT,
	BKSP,
};

typedef struct Button {
	enum Op op;
	int a;
	int b;
} Button;

bool consume_int(const char** p, int* n) {
	bool ret = false;
	*n = 0;
	while (**p >= '0' && **p <= '9') {
		*n = *n * 10 + (**p - '0');
		++*p;
		ret = true;
	}
	return ret;
}

void expand(const Heap *heap, const Button *buttons, size_t num_buttons) {
	size_t len = heap->length;
	for (size_t i = 0; i < len; ++i) {
		for (size_t j = 0; j < num_buttons; ++j) {
			uint32_t n = *(uint32_t *)HEAP_GET(heap, i);

			Button b = buttons[j];
			switch (b.op) {
			case APPEND: n = n * 10 + b.a; break;
			case MUL: n *= b.a; break;
			case DIV: n /= b.a; break;
			case SUBST: {
				uint32_t r = 0;
				uint32_t m = 1;
				if (n == 0 && b.a == 0) {
					r = b.b;
				}
				while (n) {
					if (n % 10 == b.a) {
						r = r + b.b * m;
					} else {
						r = r + (n % 10) * m;
					}
					n /= 10;
					m *= 10;
				}
				n = r;
				break;
			}
			case OCT: {
				uint32_t r = 0;
				uint32_t m = 1;
				while (n) {
					r = r + (n % 8) * m;
					n /= 8;
					m *= 10;
				}
				n = r;
				break;
			}
			case BKSP: n /= 10; break;
			default: assert(0);
			}

			if (n < 10'000) {
				heap_push_back(heap, &n);
			}
		}
	}

	heap_dedup(heap);
}

int cmp_u32(void* pcounts, const void* pa, const void* pb) {
	const uint32_t *a = pa;
	const uint32_t *b = pb;
	if (*a < *b) {
		return -1;
	} else if (*a > *b) {
		return 1;
	} else {
		return 0;
	}
}

void run(const char* title, const char* input) {
	Button buttons[MAX_BUTTONS] = {0};
	size_t num_buttons = 0;

	const char *p = input;
	while (*p) {
		if (*p == '[') {
			++p;
			if (consume_int(&p, &buttons[num_buttons].a)) {
				if (*p == ']') {
					buttons[num_buttons++].op = APPEND;
					p++;
				} else if (*p == '-' && p[1] == '>') {
					p += 2;
					bool ok = consume_int(&p, &buttons[num_buttons].b);
					assert(ok);
					assert(*p++ == ']');
					buttons[num_buttons++].op = SUBST;
				} else {
					assert(0);
				}
			} else if (*p == '*') {
				++p;
				bool ok = consume_int(&p, &buttons[num_buttons].a);
				assert(ok);
				assert(*p++ == ']');
				buttons[num_buttons++].op = MUL;
			} else if (*p == '/') {
				++p;
				bool ok = consume_int(&p, &buttons[num_buttons].a);
				assert(ok);
				assert(*p++ == ']');
				buttons[num_buttons++].op = DIV;
			} else if (!memcmp(p, "oct", 3)) {
				p += 3;
				assert(*p++ == ']');
				buttons[num_buttons++].op = OCT;
			} else if (!memcmp(p, "bksp", 4)) {
				p += 4;
				assert(*p++ == ']');
				buttons[num_buttons++].op = BKSP;
			}
		} else if (*p == ' ' || *p == '\n') {
			++p;
		} else {
			printf("Unknown %c\n", *p++);
		}
	}

	//for (size_t i = 0; i < MAX_BUTTONS; ++i) {
	//	printf("button %d %d %d\n", buttons[i].op, buttons[i].a, buttons[i].b);
	//}

	#define CAPACITY 100000
	uint32_t *buf0 = calloc(CAPACITY, sizeof(uint32_t));
	Heap h0;
	HEAP_INIT(h0, uint32_t, CAPACITY, buf0, NULL, cmp_u32);

	uint32_t zero = 0;
	heap_push_back(&h0, &zero);

	for (size_t i = 0; i < 3; ++i) {
		expand(&h0, buttons, num_buttons);
	}

	int part1 = 0;
	for (size_t i = 0; i < h0.length; ++i) {
		//printf("%d\n", buf0[i]);
		part1 += buf0[i];
	}

	printf("Part 1: %s: %d\n", title, part1);

	for (size_t i = 0; i < 20; ++i) {
		size_t prev = h0.length;

		expand(&h0, buttons, num_buttons);

		//printf("%zd...\n", h0.length);
		if (h0.length == prev) {
			break;
		}
	}

	int part2 = 0;
	for (size_t i = 0; i < h0.length; ++i) {
		part2 += buf0[i];
	}

	printf("Part 2: %s: %d\n", title, part2);
}

int main() {
	run("demo", "[9] [*9] [/2] [1->9] [oct] [bksp]\n");
	run("input", slurp("input.txt"));
}