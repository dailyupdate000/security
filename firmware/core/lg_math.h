/*
 * lg_math.h -- tiny math helpers so the firmware needs no libm.
 * lg_math.h —— 小型数学函数，固件因此不需要 libm 数学库。
 *
 * Only used at start-up (filter coefficients, sine table), so speed does not
 * matter; accuracy is better than 1e-12 for |x| < 1000.
 * 只在启动时使用（滤波器系数、正弦表），速度无所谓；|x| < 1000 时精度优于 1e-12。
 */
#ifndef LG_MATH_H
#define LG_MATH_H

#define LG_PI 3.14159265358979323846

/* cos(x) by range reduction to [-pi, pi] and a Taylor series.
 * 先把 x 归约到 [-pi, pi]，再用泰勒级数计算 cos(x)。 */
static inline double lg_cos(double x)
{
    const double two_pi = 2.0 * LG_PI;
    long k = (long)(x / two_pi);
    x -= (double)k * two_pi;
    if (x > LG_PI)  x -= two_pi;
    if (x < -LG_PI) x += two_pi;
    double x2 = x * x, term = 1.0, sum = 1.0;
    for (int n = 1; n < 20; n++) {          /* term_n = (-1)^n x^(2n) / (2n)! */
        term *= -x2 / (double)((2 * n - 1) * (2 * n));
        sum += term;
    }
    return sum;
}

static inline double lg_sin(double x) { return lg_cos(x - LG_PI / 2.0); }

#endif
