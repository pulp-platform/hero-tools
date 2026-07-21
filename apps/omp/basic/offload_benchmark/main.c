// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Cyril Koenig <cykoenig@iis.ee.ethz.ch>
//
// Cross-platform OpenMP offloading benchmark

////// Device includes /////
#ifdef __HERO_DEV
#include "libhero/device/hero_64.h"
#define printf printf_
extern int printf_(__device const char *format, ...);
#ifdef __HERO_CARFIELD_SPATZ_CLUSTER
#include "carfield/spatz_runtime.h"
#endif // __HERO_CARFIELD_SPATZ_CLUSTER
#ifdef __HERO_CARFIELD_SNITCH_CLUSTER
#include "carfield/snitch_runtime.h"
#endif // __HERO_CARFIELD_SNITCH_CLUSTER

////// HOST includes /////
#else
#include <libhero/host/hero_api.h>
#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#endif
///// ALL includes /////

///// END includes /////

#pragma omp begin declare target device_type(host)
int main(int argc, char *argv[]) {

  uint32_t tmp_1;
  uint32_t tmp_2;

  uint32_t A[256];

  for (int i = 0; i < rand() % 250000; i++)
    asm volatile("nop");

  // Benchmark omp init

  hero_add_timestamp("enter_omp_init", __func__, 1);

#pragma omp target device(1)
  { asm volatile("nop"); }

  // Benchmark offloads

  for (int i = 0; i < 5; i++) {

    // Benchmark simple offload

    hero_add_timestamp("enter_omp_nop", __func__, 1);

#pragma omp target device(1)
    { asm volatile("nop"); }

    tmp_1 = 5;
    tmp_2 = 10;

    // Benchmark offload with data copy to

    hero_add_timestamp("enter_omp_map_to", __func__, 1);

#pragma omp target device(1) map(to : tmp_1)
    { volatile uint32_t local_tmp_1 = tmp_1; }

    // Benchmark offload with data copy to_from

    hero_add_timestamp("enter_omp_map_to_from", __func__, 1);

#pragma omp target device(1) map(tofrom : tmp_1, tmp_2)
    { tmp_1 = tmp_2; }

    if (tmp_1 != tmp_2)
      printf("Error: map to_from did not work");
  }

  hero_add_timestamp("end", __func__, 1);

#ifndef __HERO_1
  // Print all the recorded timestamps
  hero_print_timestamp();

  // Print the device cycles per region
  for (int i = 0; i < hero_num_device_cycles; i++)
    printf("%u - ", hero_device_cycles[i]);
  printf("\n");
#endif

  return 0;
}
#pragma omp end declare target