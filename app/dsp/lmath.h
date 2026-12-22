/* SPDX-License-Identifier: MPL-2.0 */
/* LILY's small single-precision maths: no libm, no double (the FM-1's FPU is float only). */
#pragma once
#include <stdint.h>
#define LM static inline __attribute__((always_inline, unused))
#if defined(__PI32V2__)
#define LI_POOL __attribute__((section(".pool")))
#else
#define LI_POOL
#endif
LM float lm_clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
LM float lm_abs(float v) { return v < 0.0f ? -v : v; }
LM float lm_min(float a, float b) { return a < b ? a : b; }
LM float lm_max(float a, float b) { return a > b ? a : b; }
/* sin of t turns (|t| < 2^23): a 7th-order odd polynomial, error < 2e-5 */
LM float lm_sint(float t)
{
    float x2;
    t -= (float)(int32_t)t;
    if (t < 0.0f)
        t += 1.0f;
    if (t > 0.75f)
        t -= 1.0f;
    else if (t > 0.25f)
        t = 0.5f - t;
    x2 = t * t;
    return t * (6.2831853f + x2 * (-41.341702f + x2 * (81.60525f - x2 * 76.05f)));
}
LM float lm_sin(float r) { return lm_sint(r * 0.15915494f); }
LM float lm_cos(float r) { return lm_sint(r * 0.15915494f + 0.25f); }
/* 2^x, |x| < 30 */
LM float lm_exp2(float x)
{
    union { float f; uint32_t u; } r;
    int32_t i = (int32_t)x;
    float f;
    if (x < (float)i)
        i--;
    f = x - (float)i;
    r.u = (uint32_t)(i + 127) << 23;
    return r.f * (1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0554960f + f * (0.0091636f + f * 0.0020667f)))));
}
/* log2 x, x > 0 (error < 0.01: levels) */
LM float lm_log2(float x)
{
    union { float f; uint32_t u; } r;
    float m;
    r.f = x;
    m = (float)((int32_t)(r.u >> 23) - 127);
    r.u = (r.u & 0x7FFFFFu) | 0x3F800000u;
    return m + (-0.344845f * r.f + 2.024658f) * r.f - 1.674873f;
}
LM float lm_exp(float x) { return x < -20.0f ? 0.0f : lm_exp2(x * 1.4426950f); }
/* tan(pi x), 0 < x < 0.45 */
LM float lm_tanpi(float x) { return lm_sint(0.5f * x) / lm_sint(0.5f * x + 0.25f); }
LM uint32_t lm_rand(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
LM float lm_noise(uint32_t *s) { return (float)(int32_t)lm_rand(s) * 4.6566129e-10f; }   /* -1 .. 1 */
