// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Cyril Koenig   <cykoenig@iis.ee.ethz.ch>

#include <cblas.h>
#include <stdio.h>
#include <stdlib.h>

#include "utils.h"

int main(int argc, char *argv[])
{
    blasint m = 64;
    double *A_ptr, *B_ptr, *C_ptr;

    A_ptr = aligned_alloc(0x1000, m*m*sizeof(double));
    B_ptr = aligned_alloc(0x1000, m*m*sizeof(double));
    C_ptr = aligned_alloc(0x1000, m*m*sizeof(double));

    printf("hoy %llx %llx %llx\n\r", A_ptr, B_ptr, C_ptr);

    //init_omp_target();

    cblas_ddot(m, A_ptr, 1, B_ptr, 1);

    cblas_dgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, m, m, m, 1., A_ptr, m, B_ptr, m, 0., C_ptr, m);
    
    printf("%f\n\r", C_ptr[0]);

    free(A_ptr);
    free(B_ptr);
    free(C_ptr);

    //cblas_sdot(m, A_ptr, 1, B_ptr, 1);

    return 0;
}
