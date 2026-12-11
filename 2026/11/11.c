#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <inttypes.h>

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

typedef struct Instr {
	int64_t n;
	int64_t limit;
	int sign;
	int cmp; // -1 = acc<limit, 1 = acc>limit
} Instr;

#define MAX_INSTR 256

typedef struct Range {
	int64_t min;
	int64_t max;
} Range;

int cmp_range(void* pcounts, const void* pa, const void* pb) {
	const Range *a = pa;
	const Range *b = pb;
	if (a->min < b->min) return -1;
	if (a->min > b->min) return 1;
	if (a->max < b->max) return -1;
	if (a->max > b->max) return 1;
	return 0;
}

int64_t clamp_add(int64_t a, int64_t b) {
	return a + b;
}
int64_t clamp_sub(int64_t a, int64_t b) {
	return a - b;
}

void apply(Instr *ins, Range *range) {
	if (ins->sign > 0) {
		range->min = clamp_add(range->min, ins->n);
		range->max = clamp_add(range->max, ins->n);
	} else {
		range->min = clamp_sub(ins->n, range->min);
		range->max = clamp_sub(ins->n, range->max);
	}

	if (range->min > range->max) {
		int64_t t = range->min;
		range->min = range->max;
		range->max = t;
	}
}

void p1(Instr *instr, size_t num_instr, size_t start) {
	for (int64_t j = -100000; j < 100000; ++j) {
		int64_t acc = j;
		for (size_t i = start; i < num_instr; ++i) {
			Instr ins = instr[i];
			//printf("%c %jd, %c %jd\n", ins.sign ? '+' : '-', ins.n, ins.cmp == 1 ? '>' : ins.cmp == -1 ? '<' : '~', ins.limit);
			if (ins.cmp == 0 || (ins.cmp < 0 && acc < ins.limit) || (ins.cmp > 0 && acc > ins.limit)) {
				acc = ins.n + acc * ins.sign;
			}
		}
		if (acc == 2026) {
			printf("{%jd}", j);
		}
	}
	printf("\n");
}

void run(const char *title, const char *input) {
	Instr instr[MAX_INSTR];
	size_t num_instr = 0;

	for (const char *line = input; line; line = strstr(line, "\n")) {
		intmax_t a;
		while (*line == '\n') ++line;
		if (!*line) break;
		int n;
		if (sscanf(line, "acc = acc + %jd%n", &a, &n) == 1) {
			instr[num_instr] = (Instr) {a, 0, +1, 0};
		} else if (sscanf(line, "acc = %jd - acc%n", &a, &n) == 1) {
			instr[num_instr] = (Instr) {a, 0, -1, 0};
		} else {
			assert(0);
		}
		if (sscanf(line + n, " if acc < %jd", &a) == 1) {
			instr[num_instr].limit = a;
			instr[num_instr].cmp = -1;
		} else if (sscanf(line + n, " if acc > %jd", &a) == 1) {
			instr[num_instr].limit = a;
			instr[num_instr].cmp = 1;
		}
		num_instr++;
	}

	int64_t part1 = 2026;
	for (size_t i = 0; i < num_instr; ++i) {
		Instr ins = instr[i];
		//printf("%c %jd, %c %jd\n", ins.sign ? '+' : '-', ins.n, ins.cmp == 1 ? '>' : ins.cmp == -1 ? '<' : '~', ins.limit);
		if (ins.cmp == 0 || (ins.cmp < 0 && part1 < ins.limit) || (ins.cmp > 0 && part1 > ins.limit)) {
			part1 = ins.n + part1 * ins.sign;
		}
	}

	printf("Part 1: %s: %" PRId64 "\n", title, part1);

#define MAX_RANGES (1024*1024)
	Range *ranges1_buf = calloc(sizeof(Range), MAX_RANGES);
	Range *ranges2_buf = calloc(sizeof(Range), MAX_RANGES);
	Heap ranges1, ranges2;
	HEAP_INIT(ranges1, Range, MAX_RANGES, ranges1_buf, NULL, cmp_range);
	HEAP_INIT(ranges2, Range, MAX_RANGES, ranges2_buf, NULL, cmp_range);

	//Range start = { 10000, 20000 };
	Range start = { 2026, 2027 };
	heap_push_back(&ranges1, &start);

	//for (size_t i = 0; i < num_instr; ++i) {
	for (size_t i = 0; ; ++i) {
		printf("Instr %zd, %zd ranges\n", i, ranges1.length);
		//for (size_t j = 0; j < ranges1.length; ++j) {
		//	Range r = ranges1_buf[j];
		//	printf(" [%jd,%jd)", r.min, r.max);
		//}
		//printf("\n");

		//p1(instr, num_instr, num_instr - i);

		if (i == num_instr) break;
		//if (i == 2) break;

		Instr ins = instr[num_instr - 1 - i];
		printf("%c %jd, %c %jd\n", ins.sign > 0 ? '+' : '-', ins.n, ins.cmp == 1 ? '>' : ins.cmp == -1 ? '<' : '~', ins.limit);

		heap_reset(&ranges2);

		for (size_t j = 0; j < ranges1.length; ++j) {
			Range acc = ranges1_buf[j];

			// For any subrange of 'acc' that's outside limits, we might have stayed in that subrange
			if (ins.cmp == 0) {
				Range r1;
				if (ins.sign > 0) {
					r1.min = acc.min - ins.n;
					r1.max = acc.max - ins.n;
				} else {
					r1.min = ins.n - (acc.max - 1);
					r1.max = ins.n - acc.min + 1;
				}
				heap_push_back(&ranges2, &r1);
			} else if (ins.cmp > 0) {
				// 25-prev if prev>12
				// => acc = [10, 11, 12, 13, 14]
				//
				// r1 = [10, 11, 12] = [acc.min .. limit+1]
				// r2 = [11, 12, 13, 14, 15] = [25-(acc.max-1) .. 25-acc.min]
				//
				// 
				// 25+prev if prev>12
				// => acc = [10, 11, 12, 13, 14]
				//
				// r1 = [10, 11, 12] = [acc.min .. limit+1]
				// r2 = [-15, -14, ... -11] = [acc.min-25, acc.max-25]
				//
				Range r1, r2;
				r1.min = acc.min;
				r1.max = min(acc.max, ins.limit + 1);
				r2.min = max(acc.min, ins.limit + 1);
				r2.max = acc.max;

				if (ins.sign > 0) {
					r2.min = max(ins.limit + 1, acc.min - ins.n);
					r2.max = max(ins.limit + 1, acc.max - ins.n);
				} else {
					r2.min = max(ins.limit + 1, ins.n - (acc.max - 1));
					r2.max = max(ins.limit + 1, ins.n - acc.min + 1);
				}

				//printf("> s=%d acc=[%d %d] r1=[%d %d] r2=[%d %d]\n", ins.sign, acc.min, acc.max, r1.min, r1.max, r2.min, r2.max);
				if (r1.min < r1.max) {
					heap_push_back(&ranges2, &r1);
				}
				if (r2.min < r2.max) {
					heap_push_back(&ranges2, &r2);
				}
			} else if (ins.cmp < 0) {
				// 5-prev if prev<12
				// => acc = [10, 11, 12, 13, 14]
				//
				// r1 = [-5, -6, -7, -8, -9] = [5-(acc.max-1) .. 5-acc.min+1]
				// r2 = [12, 13, 14] = [limit .. acc.max]
				//
				// 
				// 5+prev if prev<12
				// => acc = [10, 11, 12, 13, 14]
				//
				// r1 = [5, 6, .. 9] = [acc.min-5, acc.max-5]
				// r2 = [12, 13, 14] = [limit .. acc.max]
				//
				Range r1, r2;
				r1.min = acc.min;
				r1.max = min(acc.max, ins.limit);
				r2.min = max(acc.min, ins.limit);
				r2.max = acc.max;

				if (ins.sign > 0) {
					r1.min = min(ins.limit, acc.min - ins.n);
					r1.max = min(ins.limit, acc.max - ins.n);
				} else {
					r1.min = min(ins.limit, ins.n - (acc.max - 1));
					r1.max = min(ins.limit, ins.n - acc.min + 1);
				}
				//printf("< s=%d acc=[%d %d] r1=[%d %d] r2=[%d %d]\n", ins.sign, acc.min, acc.max, r1.min, r1.max, r2.min, r2.max);
				if (r1.min < r1.max) {
					heap_push_back(&ranges2, &r1);
				}
				if (r2.min < r2.max) {
					heap_push_back(&ranges2, &r2);
				}
			}
		}

		heap_dedup(&ranges2);
		heap_reset(&ranges1);

		for (size_t j = 0; j < ranges2.length; ) {
			size_t k = j + 1;
			while (k < ranges2.length && ranges2_buf[j].max >= ranges2_buf[k].min) {
				ranges2_buf[j].max = max(ranges2_buf[j].max, ranges2_buf[k].max);
				++k;
			}
			heap_push_back(&ranges1, &ranges2_buf[j]);
			j = k;
		}

		//ranges1.length = ranges2.length;
		//memcpy(ranges1_buf, ranges2_buf, sizeof(Range) * ranges2.length);
	}

	int64_t part2 = 0;
	for (size_t j = 0; j < ranges1.length; ++j) {
		part2 += ranges1_buf[j].max - ranges1_buf[j].min;
	}
	printf("\n");

	printf("Part 2: %s: %zd\n", title, part2);
}

int main() {
	run("example", slurp("example.txt"));
	run("input", slurp("input.txt"));
}