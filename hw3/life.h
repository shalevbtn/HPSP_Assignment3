#ifndef LIFE_H
#define LIFE_H
#include <stddef.h>
#include <stdint.h>

enum { LIFE_OK = 0, LIFE_ERROR = 1, LIFE_TODO = 2 };

uint8_t next_cell(const uint8_t *src, size_t h, size_t w,
                  size_t r, size_t c);
int simulate_seq(uint8_t *a, uint8_t *b, size_t h, size_t w,
                 size_t steps, uint64_t *alive);
int simulate_pthreads(uint8_t *a, uint8_t *b, size_t h, size_t w,
                      size_t steps, uint64_t *alive, size_t threads);
int simulate_persistent(uint8_t *a, uint8_t *b, size_t h, size_t w,
                        size_t steps, uint64_t *alive, size_t threads);
int simulate_openmp(uint8_t *a, uint8_t *b, size_t h, size_t w,
                    size_t steps, uint64_t *alive, size_t threads);

/* Fail fast on a POSIX thread error (except barrier serial return). */
void life_pthread_check(int rc, const char *operation);
#endif
