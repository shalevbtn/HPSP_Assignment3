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
    unsigned neighbors = 0;
    size_t first_row = r ? r - 1 : r;
    size_t last_row = r + 1 < h ? r + 1 : r;
    size_t first_col = c ? c - 1 : c;
    size_t last_col = c + 1 < w ? c + 1 : c;

    for (size_t row = first_row; row <= last_row; ++row) {
        for (size_t col = first_col; col <= last_col; ++col) {
            if (row != r || col != c)
                neighbors += src[row * w + col];
        }
    }
    return (uint8_t)(neighbors == 3 ||
                     (neighbors == 2 && src[r * w + c] != 0));
}

/* Compute complete rows from one generation, with a private population count. */
static uint64_t compute_rows(const uint8_t *src, uint8_t *dst,
                             size_t h, size_t w, size_t begin, size_t end) {
    uint64_t count = 0;
    for (size_t r = begin; r < end; ++r) {
        for (size_t c = 0; c < w; ++c) {
            uint8_t state = next_cell(src, h, w, r, c);
            dst[r * w + c] = state;
            count += state;
        }
    }
    return count;
}

int simulate_seq(uint8_t *a, uint8_t *b, size_t h, size_t w,
                 size_t steps, uint64_t *alive) {
    uint8_t *src = a, *dst = b;
    for (size_t g = 0; g < steps; ++g) {
        alive[g] = compute_rows(src, dst, h, w, 0, h);
        uint8_t *tmp = src;
        src = dst;
        dst = tmp;
    }
    return LIFE_OK;
}

typedef struct {
    const uint8_t *src;
    uint8_t *dst;
    size_t h, w, begin, end;
    uint64_t count;
} basic_worker_args;

static void *basic_worker(void *arg) {
    basic_worker_args *worker = arg;
    worker->count = compute_rows(worker->src, worker->dst, worker->h,
                                 worker->w, worker->begin, worker->end);
    return NULL;
}

int simulate_pthreads(uint8_t *a, uint8_t *b, size_t h, size_t w,
                      size_t steps, uint64_t *alive, size_t threads) {
    if (steps == 0)
        return LIFE_OK;

    pthread_t *ids = malloc(threads * sizeof(*ids));
    basic_worker_args *workers = malloc(threads * sizeof(*workers));
    if (!ids || !workers) {
        free(ids);
        free(workers);
        return LIFE_ERROR;
    }

    uint8_t *src = a, *dst = b;
    for (size_t g = 0; g < steps; ++g) {
        for (size_t i = 0; i < threads; ++i) {
            workers[i] = (basic_worker_args){
                .src = src, .dst = dst, .h = h, .w = w,
                .begin = h * i / threads, .end = h * (i + 1) / threads,
                .count = 0
            };
            life_pthread_check(pthread_create(&ids[i], NULL, basic_worker,
                                              &workers[i]), "pthread_create");
        }
        uint64_t count = 0;
        for (size_t i = 0; i < threads; ++i) {
            life_pthread_check(pthread_join(ids[i], NULL), "pthread_join");
            count += workers[i].count;
        }
        alive[g] = count;
        uint8_t *tmp = src;
        src = dst;
        dst = tmp;
    }

    free(ids);
    free(workers);
    return LIFE_OK;
}

typedef struct {
    uint8_t *a, *b;
    size_t h, w, begin, end, steps, index;
    uint64_t *counts;
    pthread_barrier_t *barrier;
} persistent_worker_args;

static void *persistent_worker(void *arg) {
    persistent_worker_args *worker = arg;
    for (size_t g = 0; g < worker->steps; ++g) {
        const uint8_t *src = g % 2 == 0 ? worker->a : worker->b;
        uint8_t *dst = g % 2 == 0 ? worker->b : worker->a;
        worker->counts[worker->index * worker->steps + g] =
            compute_rows(src, dst, worker->h, worker->w,
                         worker->begin, worker->end);

        /* The next generation cannot read or overwrite either buffer yet. */
        if (g + 1 < worker->steps) {
            int rc = pthread_barrier_wait(worker->barrier);
            if (rc != 0 && rc != PTHREAD_BARRIER_SERIAL_THREAD)
                life_pthread_check(rc, "pthread_barrier_wait");
        }
    }
    return NULL;
}

int simulate_persistent(uint8_t *a, uint8_t *b, size_t h, size_t w,
                        size_t steps, uint64_t *alive, size_t threads) {
    if (steps == 0)
        return LIFE_OK;

    pthread_t *ids = malloc(threads * sizeof(*ids));
    persistent_worker_args *workers = malloc(threads * sizeof(*workers));
    uint64_t *counts = malloc(steps * threads * sizeof(*counts));
    if (!ids || !workers || !counts) {
        free(ids);
        free(workers);
        free(counts);
        return LIFE_ERROR;
    }

    pthread_barrier_t barrier;
    life_pthread_check(pthread_barrier_init(&barrier, NULL, (unsigned)threads),
                       "pthread_barrier_init");
    for (size_t i = 0; i < threads; ++i) {
        workers[i] = (persistent_worker_args){
            .a = a, .b = b, .h = h, .w = w,
            .begin = h * i / threads, .end = h * (i + 1) / threads,
            .steps = steps, .index = i,
            .counts = counts, .barrier = &barrier
        };
        life_pthread_check(pthread_create(&ids[i], NULL, persistent_worker,
                                          &workers[i]), "pthread_create");
    }
    for (size_t i = 0; i < threads; ++i)
        life_pthread_check(pthread_join(ids[i], NULL), "pthread_join");
    life_pthread_check(pthread_barrier_destroy(&barrier), "pthread_barrier_destroy");

    for (size_t g = 0; g < steps; ++g) {
        uint64_t count = 0;
        for (size_t i = 0; i < threads; ++i)
            count += counts[i * steps + g];
        alive[g] = count;
    }
    free(ids);
    free(workers);
    free(counts);
    return LIFE_OK;
}

int simulate_openmp(uint8_t *a, uint8_t *b, size_t h, size_t w,
                    size_t steps, uint64_t *alive, size_t threads) {
    uint8_t *src = a, *dst = b;
    for (size_t g = 0; g < steps; ++g) {
        uint64_t count = 0;
        #pragma omp parallel for num_threads(threads) schedule(static) reduction(+:count)
        for (size_t r = 0; r < h; ++r) {
            for (size_t c = 0; c < w; ++c) {
                uint8_t state = next_cell(src, h, w, r, c);
                dst[r * w + c] = state;
                count += state;
            }
        }
        /* The implicit barrier completes all writes and the reduction. */
        alive[g] = count;
        uint8_t *tmp = src;
        src = dst;
        dst = tmp;
    }
    return LIFE_OK;
}
