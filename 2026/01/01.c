#include <stdio.h>
#include <stdbool.h>
#include <assert.h>
#include <stdint.h>
#include <memory.h>

#define fail(...) do { fprintf(stderr, __VA_ARGS__); abort() } while (0)

#define MAX_NUM 1000

// Heap based on CLR (Introduction to Algorithms), chapter 7

// Combination of heap and vector.
// Typical usage: initialise struct with `HEAP_INIT`
// provide data as vector with `heap_push_back`,
// convert to heap with `heap_build`,
// use as heap with `heap_extract_max`.
typedef struct Heap {
	size_t element_size;
	size_t capacity;  // allocated size of `data`
	size_t length;    // number of elements with defined values; <= capacity
	size_t heap_size; // number of elements that satisfy the heap property; <= length
	void *data;
	void *ctx;
	int (*cmp)(void *ctx, void *a, void *b);
} Heap;

// `buf` should be a pointer to `T buf[capacity]`
#define HEAP_INIT(heap, T, capacity, buf, ctx, cmp)					\
	do {															\
		heap = (Heap){ sizeof(T), capacity, 0, 0, buf, ctx, cmp };	\
	} while (0)

#define HEAP_PARENT(i) (((i) - 1) / 2)
#define HEAP_LEFT(i) ((i) * 2 + 1)
#define HEAP_RIGHT(i) ((i) * 2 + 2)
#define HEAP_GET(heap, i) ((void *)((uintptr_t)(heap)->data + (i) * (heap)->element_size))
#define HEAP_CMP(heap, i, j) ((heap)->cmp((heap)->ctx, HEAP_GET(heap, i), HEAP_GET(heap, j)))

static void memswap(void* a, void* b, size_t n) {
	uint8_t *au8 = a;
	uint8_t *bu8 = b;
	for (size_t i = 0; i < n; ++i) {
		uint8_t t = au8[i];
		au8[i] = bu8[i];
		bu8[i] = t;
	}
}

static void heapify(Heap *heap, size_t i) {
	size_t l = HEAP_LEFT(i);
	size_t r = HEAP_RIGHT(i);
	size_t largest;
	if (l < heap->heap_size && HEAP_CMP(heap, l, i) > 0) {
		largest = l;
	} else {
		largest = i;
	}
	if (r < heap->heap_size && HEAP_CMP(heap, r, largest) > 0) {
		largest = r;
	}
	if (largest != i) {
		memswap(HEAP_GET(heap, i), HEAP_GET(heap, largest), heap->element_size);
		heapify(heap, largest);
	}
}

static bool heap_is_valid(Heap *heap) {
	for (size_t i = 1; i < heap->heap_size; ++i) {
		if (HEAP_CMP(heap, HEAP_PARENT(i), i) < 0) {
			return false;
		}
	}
	return true;
}

static bool heap_is_sorted(Heap *heap) {
	for (size_t i = 1; i < heap->length; ++i) {
		if (HEAP_CMP(heap, i - 1, i) > 0) {
			return false;
		}
	}
	return true;
}

// Convert from vector to heap
static void heap_build(Heap *heap) {
	heap->heap_size = heap->length;
	for (size_t i = 0; i < heap->length / 2; ++i) {
		heapify(heap, heap->length / 2 - 1 - i);
	}

	assert(heap_is_valid(heap));
}

// Sort as vector
static void heap_sort(Heap *heap) {
	heap_build(heap);

	for (size_t i = heap->length - 1; i >= 1; --i) {
		memswap(HEAP_GET(heap, 0), HEAP_GET(heap, i), heap->element_size);
		heap->heap_size -= 1;
		heapify(heap, 0);
	}

	assert(heap_is_sorted(heap));
}

// Extract max element from heap
static void *heap_extract_max(Heap *heap) {
	assert(heap->heap_size > 0);
	void *end = HEAP_GET(heap, heap->heap_size - 1);
	memswap(HEAP_GET(heap, 0), end, heap->element_size);
	heap->heap_size -= 1;
	heapify(heap, 0);

	assert(heap_is_valid(heap));

	return end;
}

// Add to heap.
// May corrupt vector data.
static void heap_insert(Heap *heap, void *val) {
	assert(heap->heap_size <= heap->length);
	assert(heap->length < heap->capacity);

	size_t i = heap->heap_size;
	
	heap->heap_size++;
	heap->length++;
	
	while (i > 0 && heap->cmp(heap->ctx, HEAP_GET(heap, HEAP_PARENT(i)), val) < 0) {
		memcpy(HEAP_GET(heap, i), HEAP_GET(heap, HEAP_PARENT(i)), heap->element_size);
		i = HEAP_PARENT(i);
	}
	memcpy(HEAP_GET(heap, i), val, heap->element_size);

	assert(heap_is_valid(heap));
}

// Add to vector
static void heap_push_back(Heap *heap, void *val) {
	assert(heap->length < heap->capacity);

	memcpy(HEAP_GET(heap, heap->length), val, heap->element_size);
	heap->length++;
}

int cmp_counts(void* pcounts, const void* pa, const void* pb) {
	const uint16_t *a = pa;
	const uint16_t *b = pb;
	uint16_t *counts = pcounts;
	if (counts[*a] < counts[*b]) {
		return -1;
	} else if (counts[*a] > counts[*b]) {
		return 1;
	} else {
		return 0;
	}
}

int cmp_counts_rev(void* pcounts, const void* pa, const void* pb) {
	return cmp_counts(pcounts, pb, pa);
}

int run(const char* filename) {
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

	uint16_t heap_buf[MAX_NUM];
	Heap heap;
	HEAP_INIT(heap, uint16_t, MAX_NUM, heap_buf, counts, cmp_counts);
	for (uint16_t i = 0; i < MAX_NUM; ++i) {
		if (counts[i] > 0) {
			heap_push_back(&heap, &i);
		}
	}
	heap_build(&heap);

	int part1 = 1;
	for (size_t i = 0; i < 3; ++i) {
		part1 *= *(uint16_t *)heap_extract_max(&heap);
	}

	printf("# Part 1: %d\n", part1);

	HEAP_INIT(heap, uint16_t, MAX_NUM, heap_buf, counts, cmp_counts_rev);
	for (uint16_t i = 0; i < MAX_NUM; ++i) {
		if (counts[i] > 0) {
			heap_push_back(&heap, &i);
		}
	}
	heap_build(&heap);

	int part2 = 1;
	for (size_t i = 0; i < 3; ++i) {
		part2 *= *(uint16_t *)heap_extract_max(&heap);
	}

	printf("# Part 2: %d\n", part2);

	return 0;
}

int main() {
	run("example.txt");
	run("input.txt");
}
