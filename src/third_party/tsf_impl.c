/* TinySoundFont implementation (single translation unit).
 *
 * The A30 device ships glibc 2.23; the cross toolchain's libm tags expf/powf
 * as GLIBC_2.27.  TSF only needs a handful of math functions, so route those
 * two through the double-precision entry points (GLIBC_2.4) and keep the
 * binary runnable on the device.
 */
#include <math.h>

static float a30_expf(float x)
{
    return (float)exp((double)x);
}

static float a30_powf(float x, float y)
{
    return (float)pow((double)x, (double)y);
}

#define TSF_POW   pow
#define TSF_POWF  a30_powf
#define TSF_EXPF  a30_expf
#define TSF_LOG   log
#define TSF_TAN   tan
#define TSF_LOG10 log10
#define TSF_SQRT  sqrtf
#define TSF_SQRTF sqrtf
#define TSF_IMPLEMENTATION
#include "tsf.h"
