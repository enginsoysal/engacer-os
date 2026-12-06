/* Internal operations used by the unmodified musl source files. */
#ifndef ENGACER_MUSL_LIBM_H
#define ENGACER_MUSL_LIBM_H
#include <stdint.h>
#include <math.h>

#define GET_FLOAT_WORD(word, value) do { \
    union { float f; uint32_t i; } bits = { .f = (value) }; \
    (word) = bits.i; \
} while (0)
#define SET_FLOAT_WORD(value, word) do { \
    union { float f; uint32_t i; } bits = { .i = (word) }; \
    (value) = bits.f; \
} while (0)
#define FORCE_EVAL(value) do { \
    volatile __typeof__(value) evaluated = (value); \
    (void)evaluated; \
} while (0)
#define predict_false(value) __builtin_expect(!!(value), 0)

int __rem_pio2f(float, double *);
int __rem_pio2_large(double *, double *, int, int, int);
float __sindf(double);
float __cosdf(double);
#endif
