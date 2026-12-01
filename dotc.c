#include "kernels.h"

/* sdot formula: */
/* sdot = a[0]*b[0] + a[1]*b[1] + ... + a[n-1]*b[n-1] */
void dot_c(size_t n, const double *a, const double *b, double *sdot)
{
    double sum = 0.0;
    for (size_t i = 0; i < n; i++)
        sum += a[i] * b[i];
    *sdot = sum;
}
