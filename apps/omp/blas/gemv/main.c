// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Cyril Koenig   <cykoenig@iis.ee.ethz.ch>

#include <cblas.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "libhero/host/hero_api.h"
#include "utils.h"

#define ALIGN_UP(X, Y) X

extern void sgemv_(char *, blasint *, blasint *, float *, float *, blasint *,
                   float *, blasint *, float *, float *, blasint *);
extern void dgemv_(char *, blasint *, blasint *, double *, double *, blasint *,
                   double *, blasint *, double *, double *, blasint *);

static void init_A(void *A, blasint m, blasint n, bool use_float)
{
    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < n; ++j) {
            if (use_float) {
                ((float *)A)[i * n + j] = (float)(i * n + j);
            } else {
                ((double *)A)[i * n + j] = (double)(i * n + j);
            }
        }
    }
}

static void init_x(void *x, blasint len, bool use_float)
{
    for (int i = 0; i < len; ++i) {
        if (use_float) {
            ((float *)x)[i] = (float)(i + 1);
        } else {
            ((double *)x)[i] = (double)(i + 1);
        }
    }
}

static void init_y(void *y, blasint len, bool use_float)
{
    for (int i = 0; i < len; ++i) {
        if (use_float) {
            ((float *)y)[i] = (float)(i + 1);
        } else {
            ((double *)y)[i] = (double)(i + 1);
        }
    }
}

int main(int argc, char *argv[])
{
    printf("hero gemv\n");
    if (argc < 7) {
        fprintf(stderr, "usage: %s <float|double> <m> <n> <trans> <alpha> <beta>\n", argv[0]);
        return 1;
    }

    bool use_float = strcmp(argv[1], "float") == 0 || strcmp(argv[1], "f") == 0;
    bool use_double = strcmp(argv[1], "double") == 0 || strcmp(argv[1], "d") == 0;
    if (!use_float && !use_double) {
        fprintf(stderr, "dtype must be 'float' or 'double'\n");
        return 1;
    }

    blasint m = (blasint)strtol(argv[2], NULL, 10);
    blasint n = (blasint)strtol(argv[3], NULL, 10);
    bool is_transposed = strtol(argv[4], NULL, 10) != 0;
    char trans = is_transposed ? 'T' : 'N';
    
    // Dynamically assign sizes depending on the transposition state
    // Given the sgemv_(&trans, &n, &m, ...) signature structure:
    blasint len_x = is_transposed ? n : m;
    blasint len_y = is_transposed ? m : n;

    blasint incx = 1, incy = 1;
    size_t elem_size = use_float ? sizeof(float) : sizeof(double);
    void *A_ptr, *x_ptr, *y_ptr;
    void *A_test, *x_test, *y_test;

    A_ptr    = aligned_alloc(0x1000, ALIGN_UP(m * n * elem_size, 0x1000));
    x_ptr    = aligned_alloc(0x1000, ALIGN_UP(len_x * elem_size, 0x1000));
    y_ptr    = aligned_alloc(0x1000, ALIGN_UP(len_y * elem_size, 0x1000));
    A_test   = aligned_alloc(0x1000, ALIGN_UP(m * n * elem_size, 0x1000));
    x_test   = aligned_alloc(0x1000, ALIGN_UP(len_x * elem_size, 0x1000));
    y_test   = aligned_alloc(0x1000, ALIGN_UP(len_y * elem_size, 0x1000));

    init_A(A_test, m, n, use_float);
    init_x(x_test, len_x, use_float);
    init_y(y_test, len_y, use_float);

    memcpy(A_ptr, A_test, m * n * elem_size);
    memcpy(x_ptr, x_test, len_x * elem_size);
    memcpy(y_ptr, y_test, len_y * elem_size);

    setenv("OPENBLAS_USE_HERO", "1", 1);
    openblas_hero_init();

    if (use_float) {
        float alpha = (float)atof(argv[5]);
        float beta = (float)atof(argv[6]);

        hero_add_timestamp("enter_cblas_sgemv", __func__, 0);
        sgemv_(&trans, &n, &m, &alpha, A_ptr, &n, x_ptr, &incx, &beta, y_ptr, &incy);
        hero_add_timestamp("exit_cblas_sgemv", __func__, 0);

        unsetenv("OPENBLAS_USE_HERO");

        hero_add_timestamp("enter_cblas_sgemv_test", __func__, 0);
        sgemv_(&trans, &n, &m, &alpha, A_test, &n, x_test, &incx, &beta, y_test, &incy);
        hero_add_timestamp("exit_cblas_sgemv_test", __func__, 0);
    } else {
        double alpha = atof(argv[5]);
        double beta = atof(argv[6]);

        hero_add_timestamp("enter_cblas_dgemv", __func__, 0);
        dgemv_(&trans, &n, &m, &alpha, A_ptr, &n, x_ptr, &incx, &beta, y_ptr, &incy);
        hero_add_timestamp("exit_cblas_dgemv", __func__, 0);

        unsetenv("OPENBLAS_USE_HERO");

        hero_add_timestamp("enter_cblas_dgemv_test", __func__, 0);
        dgemv_(&trans, &n, &m, &alpha, A_test, &n, x_test, &incx, &beta, y_test, &incy);
        hero_add_timestamp("exit_cblas_dgemv_test", __func__, 0);
    }

    asm volatile("fence");

#if 0
    printf("A:\n");
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            printf("%.2f ", ((use_float) ? ((float *)A_ptr)[i * n + j] : ((double *)A_ptr)[i * n + j]));
        }
        printf("\n");
    }
    printf("x:\n");
    for (int i = 0; i < len_x; i++) {
        printf("%.2f ", ((use_float) ? ((float *)x_ptr)[i] : ((double *)x_ptr)[i]));
    }
    printf("\n");
    printf("y:\n");
    for (int i = 0; i < len_y; i++) {
        printf("%.2f ", ((use_float) ? ((float *)y_ptr)[i] : ((double *)y_ptr)[i]));
    }
    printf("\n");
    printf("out:\n");
    for (int i = 0; i < len_y; i++) {
        printf("%.2f ", ((use_float) ? ((float *)y_test)[i] : ((double *)y_test)[i]));
    }
    printf("\n");
#endif

    // Verify result
    bool error = false;
    if (use_float) {
        int32_t float_error = 0;
        float *out = y_test;
        float *res = y_ptr;
        for (int i = 0; i < len_y; i++) {
            if (out[i] != res[i]) {
                if (fabsf(out[i] - res[i]) <= 1e-05f * fabsf(res[i])) {
                    float_error++;
                } else {
                    printf("nope %i (%f != %f)\n", i, out[i], res[i]);
                    error = true;
                    break;
                }
            }
        }
        if (!error) {
            printf("Result correct!\n");
        }
        printf("Number of floating point errors: %d\n", float_error);
    } else {
        double *out = y_test;
        double *res = y_ptr;
        for (int i = 0; i < len_y; i++) {
            if (out[i] != res[i]) {
                printf("nope %i (%f != %f)\n", i, out[i], res[i]);
                error = true;
                break;
            }
        }
        if (!error) {
            printf("Result correct!\n");
        }
    }

    // Print all the recorded timestamps
    hero_print_timestamp();

    // Print the device cycles per region
    for (int i = 0; i < hero_num_device_cycles; i++)
        printf("%u - ", hero_device_cycles[i]);
    printf("\n");

    hero_print_perf_device_cycles();

    free(A_ptr);
    free(x_ptr);
    free(y_ptr);
    free(A_test);
    free(x_test);
    free(y_test);

    return 0;
}
