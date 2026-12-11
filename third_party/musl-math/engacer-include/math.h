/* Freestanding declarations for the pinned musl float math subset. */
#ifndef ENGACER_MUSL_MATH_H
#define ENGACER_MUSL_MATH_H
#include <float.h>

typedef float float_t;
typedef double double_t;

#define fabsf(x) __builtin_fabsf(x)
#define isnan(x) __builtin_isnan(x)
#define M_PI_2 0x1.921fb54442d18p+0

float sinf(float);
float cosf(float);
float acosf(float);
float atan2f(float, float);
float atanf(float);
double floor(double);
double scalbn(double, int);

static inline float sqrtf(float value)
{
    float root;
    __asm__("sqrtss %1,%0" : "=x"(root) : "x"(value));
    return root;
}

#endif
