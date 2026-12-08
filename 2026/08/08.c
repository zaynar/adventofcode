#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

#ifdef __GNUC__
#define BENCHMARK 1
#else
#define BENCHMARK 0
#endif

#if BENCHMARK
#include <time.h>
#endif

void part1(const char *title, const char *seed, int start, int pw_length) {
	char password[2048];
	int len = strlen(seed);
	memcpy(password, seed, len+1);

	for (int n = 1; ; ++n) {
		if (len + n >= sizeof(password) || len > start + pw_length) {
			break;
		}
		for (int i = 0; i < n; ++i) {
			password[len++] = password[n - 1 + n - 1 - i];
		}
		password[len] = '\0';

		//printf("%d: %s\n", n, password);
	}

	password[start - 1 + pw_length] = '\0';
	printf("Part 1: %s: %s\n", title, &password[start - 1]);
}

// Get i'th character (as index into seed)
size_t get(size_t seed_len, int64_t i) {
	assert(i >= 0);
	if (i < seed_len) {
		return i;
	}

	// After 'n' steps, total length is:
	//   len = seed_len + n * (n+1) / 2
	// =>
	// 2*(len - seed_len) = n * (n+1)
	// n^2 + n - 2*(len - seed_len) = 0
	// n = (-1 +/- sqrt(1 - 4*-2*(len - seed_len)) / 2
	//
	// We want 'n' such that len >= i+1

	double nf = (-1.0 + sqrt(1.0 - 4.0*-2.0*((i+1) - seed_len))) / 2.0;
	//printf("# i=%d n=%g\n", (int)i, nf);

	int64_t n = (int64_t)ceil(nf);

	// Step n sets:
	//   pw[(len @ n-1) + j] = pw[2n - 2 - j]
	// for various j, and we specifically want:
	//   j = i - (len @ n-1)

	int64_t prev_len = seed_len + (n - 1) * n / 2;
	int64_t j = i - prev_len;
	return get(seed_len, 2 * n - 2 - j);
}


void part2(const char *title, const char *seed, int64_t start, int64_t pw_length) {
	size_t seed_len = strlen(seed);
	char password[32] = { 0 };
	assert(pw_length < sizeof(password));

#if BENCHMARK
	for (int k = 0; k < 16; ++k) {
		struct timespec t1, t2;
		clock_gettime(CLOCK_MONOTONIC, &t1);
#endif

		for (int64_t i = 0; i < pw_length; ++i) {
			password[i] = seed[get(seed_len, start - 1 + i)];
		}

#if BENCHMARK
		clock_gettime(CLOCK_MONOTONIC, &t2);
		printf("Took %f nsecs\n", ((t2.tv_sec * 1e9 + t2.tv_nsec) - (t1.tv_sec * 1e9 + t1.tv_nsec)));
	}
#endif

	printf("Part 2: %s: %s\n", title, password);
}


void run(const char *title, const char *seed, int start, int pw_length) {
	part1(title, seed, start, pw_length);
	part2(title, seed, (int64_t)start + 100'000'000'000'000, pw_length);
}

int main() {
	run("example", "abcde", 60, 8);
	run("input", "vnjqwtdb", 1683, 16);
}