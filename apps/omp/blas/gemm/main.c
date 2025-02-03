// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Cyril Koenig   <cykoenig@iis.ee.ethz.ch>

#include <cblas.h>
#include <stdio.h>
#include <stdlib.h>

#include "utils.h"

#define ALIGN_UP(X, Y) X

int main(int argc, char *argv[])
{
    blasint m = 8, n = 8, p = 8;
    double *A_ptr, *B_ptr, *C_ptr;
    double *A_test, *B_test, *C_test, *out_test;
    double alpha = 1., beta = 0.;

    A_ptr    = aligned_alloc(0x1000, ALIGN_UP(m * n *     sizeof(double), 0x1000));
    B_ptr    = aligned_alloc(0x1000, ALIGN_UP(    n * p * sizeof(double), 0x1000));
    C_ptr    = aligned_alloc(0x1000, ALIGN_UP(m *     p * sizeof(double), 0x1000));
    A_test   = aligned_alloc(0x1000, ALIGN_UP(m * n *     sizeof(double), 0x1000));
    B_test   = aligned_alloc(0x1000, ALIGN_UP(    n * p * sizeof(double), 0x1000));
    C_test   = aligned_alloc(0x1000, ALIGN_UP(m *     p * sizeof(double), 0x1000));
    out_test = aligned_alloc(0x1000, ALIGN_UP(m *     p * sizeof(double), 0x1000));

    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < n; ++j) {
            A_test[i * n + j] = i * n + j;
        }
    }

    for (int j = 0; j < n; ++j) {
        for (int k = 0; k < p; ++k) {
            B_test[j * p + k] = j * p + k;
        }
    }

    for (int i = 0; i < m; ++i) {
        for (int k = 0; k < p; ++k) {
            C_test[i * p + k] = i * p + k;
        }
    }

    memcpy(A_ptr, A_test, m * n * sizeof(double));
    memcpy(B_ptr, B_test, n * p * sizeof(double));
    memcpy(C_ptr, C_test, m * p * sizeof(double));

    printf("main.c: A: %llx\n", (unsigned long long)A_ptr);
    printf("main.c: B: %llx\n", (unsigned long long)B_ptr);
    printf("main.c: C: %llx\n", (unsigned long long)C_ptr);

    for (int i = 0; i < m; ++i){ 
        printf("main.c: A[%d]: ", i);
            for (int j = 0; j < n; ++j)
                printf("%f, ", A_ptr[i*n+j]);
        printf("\n");
    }

    for (int i = 0; i < n; ++i){ 
        printf("main.c: B[%d]: ", i);
            for (int j = 0; j < p; ++j)
                printf("%f, ", B_ptr[i*p+j]);
        printf("\n");
    }

    // #pragma omp target device(1)
    //     asm volatile ("nop");
    init_omp_target();

    //cblas_ddot(m, A_ptr, 1, B_ptr, 1);

    cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, m, n, p, alpha, A_ptr, m, B_ptr, n, beta, C_ptr, m);
    
    // printf("%f\n\r", C_ptr[0]);

    for (int i = 0; i < m; ++i) {
        for (int k = 0; k < p; ++k) {
            double res = 0;
            for (int j = 0; j < n; ++j) {
                // res += A_test[i * n + j] * B_test[j * p + k];
                res += A_test[i * n + j] * B_test[k * n + j];
            }
            res *= alpha;
            res += beta * C_test[i * p + k];
            out_test[i * p + k] = res;
        }
    }

    asm volatile("fence");

    // Verify result
    for (int i = 0; i < m * p; i++) {
        if (out_test[i] != C_ptr[i])
           printf("nope %i (%f != %f)\n", i, out_test[i], C_ptr[i]);
    }

    free(A_ptr);
    free(B_ptr);
    free(C_ptr);
    free(A_test);
    free(B_test);
    free(C_test);
    free(out_test);

    //cblas_sdot(m, A_ptr, 1, B_ptr, 1);

    return 0;
}
