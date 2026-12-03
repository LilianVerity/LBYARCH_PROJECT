// main.c
// Dot product kernel: C version vs x86-64 assembly (scalar SIMD, double precision)
// Build as x64. Test in both Debug and Release.

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <windows.h>

#define NUM_RUNS   20
#define NUM_SIZES  3
#define MIN_POWER  20          // never reduce below 2^20
#define REL_TOL    1e-9        // relative tolerance for correctness check

// x86-64 assembly kernel (asmfunc.asm)
extern void asmdot(long long int n, double* A, double* B, double* sdot);

// C kernel. noinline so the compiler can't fold the 20 timed calls in Release.
__declspec(noinline) void cdot(long long int n, double* A, double* B, double* sdot) {
    double sum = 0.0;
    for (long long int i = 0; i < n; i++) {
        sum += A[i] * B[i];
    }
    *sdot = sum;
}

// Returns 1 if a and b agree within a relative tolerance
static int close_enough(double a, double b) {
    double diff = fabs(a - b);
    double scale = fabs(a) > fabs(b) ? fabs(a) : fabs(b);
    if (scale == 0.0) return diff == 0.0;
    return diff <= REL_TOL * scale;
}

// Small deterministic tests with answers known by hand
static int run_sanity_tests(void) {
    int ok = 1;
    double r_c, r_asm;

    // Test 1: 1*5 + 2*6 + 3*7 + 4*8 = 70
    double tA[4] = { 1.0, 2.0, 3.0, 4.0 };
    double tB[4] = { 5.0, 6.0, 7.0, 8.0 };
    cdot(4, tA, tB, &r_c);
    asmdot(4, tA, tB, &r_asm);
    printf("Test 1 (expected 70.0)  : C = %.1f | x86-64 = %.1f -> %s\n",
        r_c, r_asm, (r_c == 70.0 && r_asm == 70.0) ? "PASSED" : "FAILED");
    if (!(r_c == 70.0 && r_asm == 70.0)) ok = 0;

    // Test 2: A = 1.0, B = 2.0, n = 1000 -> 2n = 2000
    enum { N2 = 1000 };
    double a2[N2], b2[N2];
    for (int i = 0; i < N2; i++) { a2[i] = 1.0; b2[i] = 2.0; }
    cdot(N2, a2, b2, &r_c);
    asmdot(N2, a2, b2, &r_asm);
    printf("Test 2 (expected 2000.0): C = %.1f | x86-64 = %.1f -> %s\n",
        r_c, r_asm, (r_c == 2000.0 && r_asm == 2000.0) ? "PASSED" : "FAILED");
    if (!(r_c == 2000.0 && r_asm == 2000.0)) ok = 0;

    return ok;
}

int main(void) {
    // Requested sizes: 2^20, 2^24, 2^30 (auto-reduced if 2^30 can't be allocated)
    int powers[NUM_SIZES] = { 20, 24, 30 };

    // Results kept for the summary table
    int    used_power[NUM_SIZES] = { 0 };
    double avg_c[NUM_SIZES] = { 0.0 };
    double avg_asm[NUM_SIZES] = { 0.0 };
    int    passed[NUM_SIZES] = { 0 };

#ifdef _DEBUG
    const char* mode = "DEBUG";
#else
    const char* mode = "RELEASE";
#endif

    printf("====================================================\n");
    printf("Dot Product Kernel: C vs x86-64 (scalar SIMD, double)\n");
    printf("Build mode : %s\n", mode);
    printf("Runs per kernel per size: %d\n", NUM_RUNS);
    printf("====================================================\n");

    if (sizeof(void*) != 8) {
        printf("WARNING: This is not an x64 build. Switch the platform to x64.\n");
        return 1;
    }

    printf("\n--- Sanity tests (deterministic) ---\n");
    if (!run_sanity_tests()) {
        printf("Sanity tests FAILED. Fix the kernels before running the big tests.\n");
        return 1;
    }

    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    srand((unsigned int)time(NULL));

    for (int p = 0; p < NUM_SIZES; p++) {
        int pw = powers[p];
        double* A = NULL;
        double* B = NULL;

        // Try the requested size first, then reduce by one power at a time
        while (pw >= MIN_POWER) {
            size_t bytes = ((size_t)1 << pw) * sizeof(double);
            A = (double*)malloc(bytes);
            B = (double*)malloc(bytes);
            if (A != NULL && B != NULL) break;
            free(A);
            free(B);
            A = B = NULL;
            printf("\n[!] Allocation failed for n = 2^%d, trying 2^%d...", pw, pw - 1);
            pw--;
        }

        if (A == NULL || B == NULL) {
            printf("\nCould not allocate memory for any size >= 2^%d. Skipping.\n", MIN_POWER);
            continue;
        }

        long long int n = 1LL << pw;
        used_power[p] = pw;

        printf("\n====================================================\n");
        printf("Vector Size n = 2^%d (%lld elements)", pw, n);
        if (pw != powers[p]) printf("  [reduced from 2^%d]", powers[p]);
        printf("\n");

        // Random doubles in [0.0, 1.0)
        for (long long int i = 0; i < n; i++) {
            A[i] = (double)rand() / ((double)RAND_MAX + 1.0);
            B[i] = (double)rand() / ((double)RAND_MAX + 1.0);
        }

        double sdot_c = 0.0, sdot_asm = 0.0;
        double total_c = 0.0, total_asm = 0.0;

        // Time C kernel only
        for (int run = 0; run < NUM_RUNS; run++) {
            QueryPerformanceCounter(&start);
            cdot(n, A, B, &sdot_c);
            QueryPerformanceCounter(&end);
            total_c += (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
        }

        // Time x86-64 kernel only
        for (int run = 0; run < NUM_RUNS; run++) {
            QueryPerformanceCounter(&start);
            asmdot(n, A, B, &sdot_asm);
            QueryPerformanceCounter(&end);
            total_asm += (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
        }

        avg_c[p] = total_c / NUM_RUNS;
        avg_asm[p] = total_asm / NUM_RUNS;
        passed[p] = close_enough(sdot_c, sdot_asm);

        printf("C Kernel Output      : %.10f\n", sdot_c);
        printf("x86-64 Kernel Output : %.10f\n", sdot_asm);
        printf("Expected approx (n/4): %.2f  (random values in [0,1))\n", (double)n / 4.0);
        printf("Absolute difference  : %.3e\n", fabs(sdot_c - sdot_asm));

        if (passed[p])
            printf("Correctness Check    : PASSED (x86-64 output matches C answer key)\n");
        else
            printf("Correctness Check    : FAILED (x86-64 output does not match C)\n");

        printf("C Average Time (%d runs)      : %.6f ms\n", NUM_RUNS, avg_c[p]);
        printf("x86-64 Average Time (%d runs) : %.6f ms\n", NUM_RUNS, avg_asm[p]);
        if (avg_asm[p] > 0.0)
            printf("Speedup (C time / x86-64 time): %.3fx\n", avg_c[p] / avg_asm[p]);

        free(A);
        free(B);
    }

    // Summary table (copy into the README)
    printf("\n====================================================\n");
    printf("SUMMARY (%s)\n", mode);
    printf("%-8s | %-14s | %-17s | %-9s | %s\n", "n", "C avg (ms)", "x86-64 avg (ms)", "Speedup", "Check");
    for (int p = 0; p < NUM_SIZES; p++) {
        if (used_power[p] == 0) continue;
        printf("2^%-6d | %-14.6f | %-17.6f | %-8.3fx | %s\n",
            used_power[p], avg_c[p], avg_asm[p],
            avg_asm[p] > 0.0 ? avg_c[p] / avg_asm[p] : 0.0,
            passed[p] ? "PASSED" : "FAILED");
    }
    printf("====================================================\n");

    return 0;
}