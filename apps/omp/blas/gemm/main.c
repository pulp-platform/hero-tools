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

extern void sgemm_(char *, char *, blasint *, blasint *, blasint *, float *, float *, blasint *,
                   float *, blasint *, float *, float *, blasint *);

static void init_A(void *A, blasint m, blasint n, blasint k, bool use_float)
{
    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < k; ++j) {
            if (use_float) {
                ((float *)A)[i * k + j] = (float)(i * n + j);
            } else {
                ((double *)A)[i * k + j] = (double)(i * n + j);
            }
        }
    }
}

static void init_B(void *B, blasint k, blasint n, bool use_float)
{
    for (int i = 0; i < k; ++i) {
        for (int j = 0; j < n; ++j) {
            if (use_float) {
                ((float *)B)[i * n + j] = (float)((i * n + j) % 10);
            } else {
                ((double *)B)[i * n + j] = (double)((i * n + j) % 10);
            }
        }
    }
}

static void init_C(void *C, blasint m, blasint n, bool use_float)
{
    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < n; ++j) {
            if (use_float) {
                ((float *)C)[i * n + j] = 0.5 * (m % 4);
            } else {
                ((double *)C)[i * n + j] = 0.5 * (m % 4);
            }
        }
    }
}

int main(int argc, char *argv[])
{
    printf("hero gemm\n");
    if (argc < 9) {
        fprintf(stderr, "usage: %s <float|double> <m> <n> <k> <transa> <transb> <alpha> <beta>\n", argv[0]);
        return 1;
    }

    bool use_float = strcmp(argv[1], "float") == 0 || strcmp(argv[1], "f") == 0;
    bool use_double = strcmp(argv[1], "double") == 0 || strcmp(argv[1], "d") == 0;
    if (!use_float && !use_double) {
        fprintf(stderr, "dtype must be 'float' or 'double'\n");
        return 1;
    }

    // A is m x k, B is k x n, C is m x n
    blasint m = (blasint)strtol(argv[2], NULL, 10);
    blasint n = (blasint)strtol(argv[3], NULL, 10);
    blasint k = (blasint)strtol(argv[4], NULL, 10); // k is the inner dimension
    char ta = strtol(argv[5], NULL, 10) ? 'T' : 'N';
    char tb = strtol(argv[6], NULL, 10) ? 'T' : 'N';
    size_t elem_size = use_float ? sizeof(float) : sizeof(double);
    void *A_ptr, *B_ptr, *C_ptr;
    void *A_test, *B_test, *C_test, *out_test;

    A_ptr    = aligned_alloc(0x1000, ALIGN_UP(m * k * elem_size, 0x1000));
    B_ptr    = aligned_alloc(0x1000, ALIGN_UP(k * n * elem_size, 0x1000));
    C_ptr    = aligned_alloc(0x1000, ALIGN_UP(m * n * elem_size, 0x1000));
    A_test   = aligned_alloc(0x1000, ALIGN_UP(m * k * elem_size, 0x1000));
    B_test   = aligned_alloc(0x1000, ALIGN_UP(k * n * elem_size, 0x1000));
    C_test   = aligned_alloc(0x1000, ALIGN_UP(m * n * elem_size, 0x1000));
    out_test = aligned_alloc(0x1000, ALIGN_UP(m * n * elem_size, 0x1000));

    init_A(A_test, m, n, k, use_float);
    init_B(B_test, k, n, use_float);
    init_C(C_test, m, n, use_float);

    //A_test[3 * k + 0] = 1;
    //A_test[2 * k + 0] = 1;
    //A_test[1 * k + 0] = 1;
    //A_test[0 * k + 0] = 1;
    // B_test[0 * n + 3] = 1;

    memcpy(A_ptr, A_test, m * k * elem_size);
    memcpy(B_ptr, B_test, k * n * elem_size);
    memcpy(C_ptr, C_test, m * n * elem_size);

    // printf("main.c: A: %llx\n", (unsigned long long)A_ptr);
    // printf("main.c: B: %llx\n", (unsigned long long)B_ptr);
    // printf("main.c: C: %llx\n", (unsigned long long)C_ptr);

    // for (int i = 0; i < m; ++i){ 
    //     printf("main.c: A[%d]: ", i);
    //         for (int j = 0; j < k; ++j)
    //             if (use_float) {
    //                 printf("%0.2f, ", ((float *)A_test)[i*k+j]);
    //             } else {
    //                 printf("%0.2f, ", ((double *)A_test)[i*k+j]);
    //             }
    //     printf("\n");
    // }

    // for (int i = 0; i < k; ++i){ 
    //     printf("main.c: B[%d]: ", i);
    //         for (int j = 0; j < n; ++j)
    //             if (use_float) {
    //                 printf("%0.2f, ", ((float *)B_test)[i*n+j]);
    //             } else {
    //                 printf("%0.2f, ", ((double *)B_test)[i*n+j]);
    //             }
    //     printf("\n");
    // }

    // init_omp_target();
    setenv("OPENBLAS_USE_HERO", "1", 1);
    openblas_hero_init();

    if (use_float) {
        float alpha = (float)atof(argv[7]);
        float beta = (float)atof(argv[8]);

        hero_add_timestamp("enter_cblas_sgemm", __func__, 0);
        sgemm_(&ta, &tb, &m, &n, &k, &alpha, A_ptr, &k, B_ptr, &k, &beta, C_ptr, &m);
        hero_add_timestamp("exit_cblas_sgemm", __func__, 0);

        unsetenv("OPENBLAS_USE_HERO");

        hero_add_timestamp("enter_cblas_sgemm_test", __func__, 0);
        sgemm_(&ta, &tb, &m, &n, &k, &alpha, A_test, &k, B_test, &k, &beta, out_test, &m);
        hero_add_timestamp("exit_cblas_sgemm_test", __func__, 0);
    } else {
        double alpha = atof(argv[7]);
        double beta = atof(argv[8]);

        hero_add_timestamp("enter_cblas_dgemm", __func__, 0);
        dgemm_(&ta, &tb, &m, &n, &k, &alpha, A_ptr, &k, B_ptr, &k, &beta, C_ptr, &m);
        hero_add_timestamp("exit_cblas_dgemm", __func__, 0);

        init_C(C_ptr, m, n, use_float);

        hero_add_timestamp("enter_cblas_dgemm", __func__, 0);
        dgemm_(&ta, &tb, &m, &n, &k, &alpha, A_ptr, &k, B_ptr, &k, &beta, C_ptr, &m);
        hero_add_timestamp("exit_cblas_dgemm", __func__, 0);

        unsetenv("OPENBLAS_USE_HERO");

        hero_inval_range(A_test, m * k * sizeof(double));
        hero_inval_range(B_test, k * n * sizeof(double));
        hero_inval_range(C_test, m * n * sizeof(double));

        hero_add_timestamp("enter_cblas_dgemm_test", __func__, 0);
        dgemm_(&ta, &tb, &m, &n, &k, &alpha, A_test, &k, B_test, &k, &beta, out_test, &m);
        hero_add_timestamp("exit_cblas_dgemm_test", __func__, 0);

        init_C(out_test, m, n, use_float);

        hero_inval_range(A_test, m * k * sizeof(double));
        hero_inval_range(B_test, k * n * sizeof(double));
        hero_inval_range(C_test, m * n * sizeof(double));

        hero_add_timestamp("enter_cblas_dgemm_test", __func__, 0);
        dgemm_(&ta, &tb, &m, &n, &k, &alpha, A_test, &k, B_test, &k, &beta, out_test, &m);
        hero_add_timestamp("exit_cblas_dgemm_test", __func__, 0);
    }

    // for (int i = 0; i < m; ++i) {
    //     for (int j = 0; j < n; ++j) {
    //         double res = 0;
    //         for (int l = 0; l < k; ++l) {
    //             res += A_test[i * k + l] * B_test[l * n + j];
    //         }
    //         res *= alpha;
    //         res += beta * C_test[i * n + j];
    //         out_test[i * n + j] = res;
    //     }
    // }

    asm volatile("fence");

    // for(int i = 0; i < m; i++) {
    //     for(int j = 0; j < n; j++) {
    //         printf("%.2f ", out_test[i * n + j]);
    //     }
    //     printf("\n");
    // }


    // printf("--------------------------------\n");

    // for(int i = 0; i < m; i++) {
    //     for(int j = 0; j < n; j++) {
    //         if (use_float) {
    //             printf("%.2f ", ((float *)C_ptr)[i * n + j]);
    //         } else {
    //             printf("%.2f ", ((double *)C_ptr)[i * n + j]);
    //         }
    //     }
    //     printf("\n");
    // }

    // Verify result
    bool error = false;
    if (use_float) {
        int32_t float_error = 0;
        float *out = out_test;
        float *res = C_ptr;
        for (int i = 0; i < m * n; i++) {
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
        double *out = out_test;
        double *res = C_ptr;
        for (int i = 0; i < m * n; i++) {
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

    // for (int i = 0; i < hero_num_perf_cycles_dev; i++)
    //     printf("(tot: %u dma: %u issue: %u compute: %u) - ", hero_perf_cycles_dev[i].tot, hero_perf_cycles_dev[i].dma, hero_perf_cycles_dev[i].issue, hero_perf_cycles_dev[i].compute);
    // printf("\n");
    hero_print_perf_device_cycles();

    free(A_ptr);
    free(B_ptr);
    free(C_ptr);
    free(A_test);
    free(B_test);
    free(C_test);
    free(out_test);

    return 0;
}
