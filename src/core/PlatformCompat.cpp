#include "Platform.h"

extern "C" {
#if defined(__MINGW32_VERSION) && (__MINGW32_VERSION < 6000000L)
    // MinGW.org 5.x lacks these entry points. Newer MinGW-w64 runtimes provide
    // them natively; these wrappers would recurse through sin[f]/cos[f] there.
    void sincos(double x, double *s, double *c) {
        *s = sin(x);
        *c = cos(x);
    }

    void sincosf(float x, float *s, float *c) {
        *s = sinf(x);
        *c = cosf(x);
    }

    int __mingw_vsscanf(const char *s, const char *format, va_list arg) {
        return vsscanf(s, format, arg);
    }
#endif

    FILE * __acrt_iob_func(unsigned index) {
        return &_iob[index];
    }

    FILE * (*_imp____acrt_iob_func)(unsigned) = __acrt_iob_func;
}
