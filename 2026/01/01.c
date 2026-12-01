#include <stdio.h>
#include <stdbool.h>
#include <assert.h>
#include <stdint.h>

#define fail(...) do { fprintf(stderr, __VA_ARGS__); abort() } while (0)

#define MAX_NUM 1000

// XXX: MSVC qsort_s is incompatible with C11 qsort_s
int cmp_counts(void* pcounts, const void* pa, const void* pb) {
	const uint16_t *a = pa;
	const uint16_t *b = pb;
	uint16_t *counts = pcounts;
	if (counts[*a] < counts[*b]) {
		return 1;
	} else if (counts[*a] > counts[*b]) {
		return -1;
	} else {
		return 0;
	}
}

int part1(const char* filename) {
	FILE* f = fopen(filename, "r");
	if (!f) {
		perror("fopen failed");
		return -1;
	}

	uint16_t counts[MAX_NUM] = {0};

	while (true) {
		int n = 0;
		int read = fscanf(f, "%d", &n);
		if (read == EOF) {
			break;
		}
		if (read != 1) {
			perror("fscanf failed");
			return read;
		}
		assert(n >= 0 && n < MAX_NUM);

		counts[n]++;
	}
	
	fclose(f);

	uint16_t sorted[MAX_NUM];
	for (int i = 0; i < MAX_NUM; ++i) {
		sorted[i] = i;
	}

	qsort_s(sorted, MAX_NUM, sizeof(sorted[0]), cmp_counts, counts);

	/*for (int i = 0; i < MAX_NUM; ++i) {
		printf("%4d %4d %d\n", i, sorted[i], counts[sorted[i]]);
	}*/

	int result = sorted[0] * sorted[1] * sorted[2];
	printf("# Part 1: %d\n", result);

	int first_z;
	for (first_z = 3; first_z < MAX_NUM && counts[sorted[first_z]] != 0; ++first_z) {}

	int result2 = sorted[first_z-1] * sorted[first_z-2] * sorted[first_z-3];
	printf("# Part 2: %d\n", result2);

	return 0;
}

int main() {
	part1("example.txt");
	part1("input.txt");
}
