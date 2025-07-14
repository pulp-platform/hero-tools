// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Cyril Koenig   <cykoenig@iis.ee.ethz.ch>

#include <cblas.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "utils.h"

#include <libhero/hero_api.h>

#define ALIGN_UP(X, Y) X

extern void dgemm_(char*, char*, int*, int*,int*, double*, double*, int*, double*, int*, double*, double*, int*);

int main(int argc, char *argv[])
{
    // A is m x k, B is k x n, C is m x n
    blasint m = 8, n = 7, k = 6; // k is the inner dimension
    double *A_ptr, *B_ptr, *C_ptr;
    double *A_test, *B_test, *C_test, *out_test;
    double alpha = 1, beta = 0.;

    A_ptr    = aligned_alloc(0x1000, ALIGN_UP(m * k *     sizeof(double), 0x1000));
    B_ptr    = aligned_alloc(0x1000, ALIGN_UP(    k * n * sizeof(double), 0x1000));
    C_ptr    = aligned_alloc(0x1000, ALIGN_UP(m *     n * sizeof(double), 0x1000));
    A_test   = aligned_alloc(0x1000, ALIGN_UP(m * k *     sizeof(double), 0x1000));
    B_test   = aligned_alloc(0x1000, ALIGN_UP(    k * n * sizeof(double), 0x1000));
    C_test   = aligned_alloc(0x1000, ALIGN_UP(m *     n * sizeof(double), 0x1000));
    out_test = aligned_alloc(0x1000, ALIGN_UP(m *     n * sizeof(double), 0x1000));

    // Fill A, B, C with some values
    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < k; ++j) {
            A_test[i * k + j] = i * k + j;
        }
    }

    for (int i = 0; i < k; ++i) {
        for (int j = 0; j < n; ++j) {
            B_test[i * n + j] = i * n + j;
        }
    }

    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < n; ++j) {
            C_test[i * n + j] = i * n + j;
        }
    }

    memcpy(A_ptr, A_test, m * k * sizeof(double));
    memcpy(B_ptr, B_test, k * n * sizeof(double));
    memcpy(C_ptr, C_test, m * n * sizeof(double));

    // printf("main.c: A: %llx\n", (unsigned long long)A_ptr);
    // printf("main.c: B: %llx\n", (unsigned long long)B_ptr);
    // printf("main.c: C: %llx\n", (unsigned long long)C_ptr);

    // for (int i = 0; i < m; ++i){ 
    //     printf("main.c: A[%d]: ", i);
    //         for (int j = 0; j < k; ++j)
    //             printf("%f, ", A_ptr[i*k+j]);
    //     printf("\n");
    // }

    // for (int i = 0; i < k; ++i){ 
    //     printf("main.c: B[%d]: ", i);
    //         for (int j = 0; j < n; ++j)
    //             printf("%f, ", B_ptr[i*n+j]);
    //     printf("\n");
    // }

    // init_omp_target();
    setenv("OPENBLAS_USE_HERO", "1", 1);
    openblas_hero_init();

    hero_add_timestamp("enter_cblas_dgemm", __func__, 0);

    char ta = 'T';
    char tb = 'N';

    // cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, m, n, k, alpha, A_ptr, k, B_ptr, n, beta, C_ptr, n);
    dgemm_(&ta, &tb, &m, &n, &k, &alpha, A_ptr, &k, B_ptr, &k, &beta, C_ptr, &m);

    hero_add_timestamp("exit_cblas_dgemm", __func__, 0);


    unsetenv("OPENBLAS_USE_HERO");
    dgemm_(&ta, &tb, &m, &n, &k, &alpha, A_test, &k, B_test, &k, &beta, out_test, &m);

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

    // Verify result
    bool error = false;
    for (int i = 0; i < m * n; i++) {
        if (out_test[i] != C_ptr[i]){
            printf("nope %i (%f != %f)\n", i, out_test[i], C_ptr[i]);
            error = true;
            break;
        }
    }
    if(!error){
        printf("Result correct!\n");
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
