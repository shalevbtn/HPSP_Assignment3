#include "life.h"
#include <pthread.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void life_pthread_check(int rc, const char *operation) {
    if (rc != 0) {
        fprintf(stderr, "%s: %s\n", operation, strerror(rc));
        exit(EXIT_FAILURE);
    }
}

uint8_t next_cell(const uint8_t *src, size_t h, size_t w,
                  size_t r, size_t c) {
    /* TODO 1: Compute the state of one cell in the next generation. */
    (void)src; (void)h; (void)w; (void)r; (void)c;
    return 0;
}

int simulate_seq(uint8_t *a, uint8_t *b, size_t h, size_t w,
                 size_t steps, uint64_t *alive) {
    /* TODO 1: Sequential simulation and per-generation counts. */
    (void)a; (void)b; (void)h; (void)w; (void)steps; (void)alive;
    return LIFE_TODO;
}

int simulate_pthreads(uint8_t *a, uint8_t *b, size_t h, size_t w,
                      size_t steps, uint64_t *alive, size_t threads) {
    /* TODO 2: Create and join workers in each generation. */
    (void)a; (void)b; (void)h; (void)w; (void)steps;
    (void)alive; (void)threads;
    return LIFE_TODO;
}

int simulate_persistent(uint8_t *a, uint8_t *b, size_t h, size_t w,
                        size_t steps, uint64_t *alive, size_t threads) {
    /* TODO 3: Reuse workers across generations with a barrier. */
    (void)a; (void)b; (void)h; (void)w; (void)steps;
    (void)alive; (void)threads;
    return LIFE_TODO;
}

int simulate_openmp(uint8_t *a, uint8_t *b, size_t h, size_t w,
                    size_t steps, uint64_t *alive, size_t threads) {
    /* TODO 4 and 5: OpenMP work sharing and reduction. */
    (void)a; (void)b; (void)h; (void)w; (void)steps;
    (void)alive; (void)threads;
    return LIFE_TODO;
}
