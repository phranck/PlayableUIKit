/**
 * @file exact.c
 * @brief Power series, short because every argument is first brought close to 0.
 */
#include <kit/exact.h>
#include <math.h>

/**
 * @brief Sine of a small angle.
 * @param angle the angle, up to an eighth of a turn in either direction
 * @return its sine
 */
static double small_sine(double angle) {
    const double square = angle * angle;
    return angle * (1.0 - square / 6.0 *
                              (1.0 - square / 20.0 *
                                         (1.0 - square / 42.0 *
                                                    (1.0 - square / 72.0 * (1.0 - square / 110.0 * (1.0 - square / 156.0))))));
}

/**
 * @brief Cosine of a small angle.
 * @param angle the angle, up to an eighth of a turn in either direction
 * @return its cosine
 */
static double small_cosine(double angle) {
    const double square = angle * angle;
    return 1.0 - square / 2.0 *
                     (1.0 - square / 12.0 *
                                (1.0 - square / 30.0 * (1.0 - square / 56.0 * (1.0 - square / 90.0 * (1.0 - square / 132.0)))));
}

/**
 * @brief Sine of an angle moved on by right angles.
 * @param angle any angle
 * @param turns number of right angles, 0 for the sine and 1 for the cosine
 * @return the sine of the moved angle
 */
static double turned_sine(double angle, int turns) {
    const double quarter = floor(angle / (UI_PI / 2.0) + 0.5);
    const double rest = angle - quarter * (UI_PI / 2.0);
    const int side = ((int)fmod(quarter, 4.0) + turns + 4) % 4;
    const double value = side % 2 == 0 ? small_sine(rest) : small_cosine(rest);
    return side < 2 ? value : -value;
}

double ui_exact_sine(double angle) { return turned_sine(angle, 0); }

double ui_exact_cosine(double angle) { return turned_sine(angle, 1); }

/**
 * @brief The series 1 + x/3 + x^2/5 and so on, which the logarithm and, with alternating signs, the arc tangent have in common.
 * @param square the number x, close to 0. Below 0 the signs alternate
 * @return its sum
 */
static double odd_series(double square) {
    double sum = 0.0;
    for (int odd = 15; odd > 0; odd -= 2) {
        sum = 1.0 / (double)odd + square * sum;
    }
    return sum;
}

double ui_exact_angle(double y, double x) {
    const double across = fabs(x);
    const double down = fabs(y);
    if (across + down <= 0.0) {
        return 0.0;
    }
    const double low = fmin(across, down) / fmax(across, down);
    // Halving the angle twice brings it below 12 degrees
    const double half = low / (1.0 + sqrt(1.0 + low * low));
    const double tangent = half / (1.0 + sqrt(1.0 + half * half));
    const double square = tangent * tangent;
    double angle = 4.0 * tangent * odd_series(-square);
    angle = down > across ? UI_PI / 2.0 - angle : angle;
    angle = x < 0.0 ? UI_PI - angle : angle;
    return y < 0.0 ? -angle : angle;
}

double ui_exact_decay(double exponent) {
    if (!(exponent > -40.0)) {
        return 0.0;
    }
    const double part = exponent / 64.0;
    double power = 1.0;
    for (int step = 9; step > 0; step--) {
        power = 1.0 + part / (double)step * power;
    }
    for (int step = 0; step < 6; step++) {
        power *= power;
    }
    return power;
}

double ui_exact_power(double base, double exponent) {
    if (!(base > 0.0)) {
        return 0.0;
    }
    // Square roots bring the base close to 1, where the series of the logarithm is short
    double root = base;
    double factor = 2.0;
    while (root < 0.9) {
        root = sqrt(root);
        factor *= 2.0;
    }
    const double part = (root - 1.0) / (root + 1.0);
    return ui_exact_decay(exponent * factor * part * odd_series(part * part));
}
