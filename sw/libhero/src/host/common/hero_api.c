// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Cyril Koenig <cykoenig@iis.ee.ethz.ch>

#include <stdint.h>
#include <sys/fcntl.h>
#include <time.h>

#include "libhero/host/debug.h"
#include "libhero/host/hero_api.h"
#include "libhero/host/io.h"

int libhero_log_level = LOG_MAX;
int device_fd;
volatile int noise_amount;

///////////////////////
///// TIMESTAMPS //////
///////////////////////

struct hero_timestamp hero_timestamps[MAX_TIMESTAMPS];
int hero_num_timestamps = 0;
int hero_num_device_cycles;
uint32_t hero_device_cycles[MAX_TIMESTAMPS];
int hero_num_dma_cycles;
uint32_t hero_dma_cycles[MAX_TIMESTAMPS];
int hero_marker_fd;

int hero_num_perf_cycles_dev = 0;
struct PerfCyclesDev hero_perf_cycles_dev[MAX_TIMESTAMPS];

static void sub_timespec(struct timespec t1, struct timespec t2, struct timespec *td) {
    td->tv_nsec = t2.tv_nsec - t1.tv_nsec;
    td->tv_sec = t2.tv_sec - t1.tv_sec;
    if (td->tv_sec > 0 && td->tv_nsec < 0) {
        td->tv_nsec += NS_PER_SECOND;
        td->tv_sec--;
    } else if (td->tv_sec < 0 && td->tv_nsec > 0) {
        td->tv_nsec -= NS_PER_SECOND;
        td->tv_sec++;
    }
}

void hero_add_timestamp(const char str_info[32], const char str_func[32], int add_to_ftrace) {
    if (hero_num_timestamps >= MAX_TIMESTAMPS) {
        printf("%s : Max timestamps\n\r", __func__);
        return;
    }
    if (!hero_marker_fd) {
        hero_marker_fd = open("/sys/kernel/tracing/trace_marker", O_WRONLY);
    }
#if HERO_TIMESTAMP_MODE == 0
    asm volatile ("csrr %0,cycle"   : "=r" (hero_timestamps[hero_num_timestamps].cycle));
#elif HERO_TIMESTAMP_MODE == 1
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &hero_timestamps[hero_num_timestamps].timespec);
#endif
    memcpy(hero_timestamps[hero_num_timestamps].str_info, str_info, 32 * sizeof(char));
    memcpy(hero_timestamps[hero_num_timestamps].str_func, str_func, 32 * sizeof(char));
    // Add to ftrace to compare with context switch
    if(add_to_ftrace)
        write(hero_marker_fd, str_info, 32);
    hero_num_timestamps++;
}

void hero_print_timestamp() {
#if HERO_TIMESTAMP_MODE == 0
    printf("info function cycle diff\n");
    for(int i = 0; i < hero_num_timestamps; i++) {
        printf("%s %s %lu %lu\n", hero_timestamps[i].str_info, hero_timestamps[i].str_func, hero_timestamps[i].cycle, (i<hero_num_timestamps-1) ? hero_timestamps[i+1].cycle - hero_timestamps[i].cycle : 0);
    }
#elif HERO_TIMESTAMP_MODE == 1
    printf("info function time diff\n");
    struct timespec diff = {0};
    for(int i = 0; i < hero_num_timestamps; i++) {
        if (i < hero_num_timestamps - 1)
            sub_timespec(hero_timestamps[i].timespec, hero_timestamps[i+1].timespec, &diff);
        printf("%s %s %d.%.9ld %ld.%.9ld\n", hero_timestamps[i].str_info, hero_timestamps[i].str_func, hero_timestamps[i].timespec.tv_sec, hero_timestamps[i].timespec.tv_nsec, diff.tv_sec, diff.tv_nsec);
    }
#endif
}

void hero_clear_timestamps() {
    hero_num_timestamps = 0;
    memset(hero_timestamps, 0, sizeof(hero_timestamps));
}

void hero_print_perf_device_cycles(){
    printf("perf cycles device: tot dma issue compute\n");
    for(int i = 0; i < hero_num_perf_cycles_dev; i++) {
        printf("%u %u %u %u\n", hero_perf_cycles_dev[i].tot, hero_perf_cycles_dev[i].dma, hero_perf_cycles_dev[i].issue, hero_perf_cycles_dev[i].compute);
    }
}

void hero_clear_perf_device_cycles() {
    hero_num_perf_cycles_dev = 0;
    memset(hero_perf_cycles_dev, 0, sizeof(hero_perf_cycles_dev));
}

int get_hero_num_perf_cycles_dev() {
    return hero_num_perf_cycles_dev;
}

struct PerfCyclesDev* get_hero_perf_cycles_dev() {
    return hero_perf_cycles_dev;
}

//////////////////////////////
///// MEMORY MANAGEMENT //////
//////////////////////////////

// Stucture containing the *device* L2 and L3 allocator
struct O1HeapInstance *l2_heap_manager, *l3_heap_manager;
uintptr_t l2_heap_start_phy, l2_heap_start_virt;
size_t l2_heap_size;
uintptr_t l3_heap_start_phy, l3_heap_start_virt;
size_t l3_heap_size;

//////////////////////////////
///// INIT              //////
//////////////////////////////

__attribute__((weak)) int hero_dev_mmap(HeroDev *dev) {
    pr_warn("%s unimplemented\n", __func__);
    return 0;
}

__attribute__((weak)) int hero_dev_munmap(HeroDev *dev) {
    pr_warn("%s unimplemented\n", __func__);
    return 0;
}

__attribute__((weak)) int hero_dev_init(HeroDev *dev) {

    pr_warn("%s unimplemented\n", __func__);
}

__attribute__((weak)) void hero_dev_reset(HeroDev *dev, unsigned full) {
    pr_warn("%s unimplemented\n", __func__);
}

//////////////////////////////
///// EXECUTION         //////
//////////////////////////////

int hero_dev_load_bin_from_mem(HeroDev *dev, void *ptr, unsigned size) {
    pr_warn("%s unimplemented\n", __func__);
    return 0;
}

__attribute__((weak)) void hero_dev_exe_start(HeroDev *dev) {
    pr_warn("%s unimplemented\n", __func__);
    while(1) {}
}

void hero_dev_exe_stop(HeroDev *dev) {
    pr_warn("%s unimplemented\n", __func__);
}

int hero_dev_exe_wait(const HeroDev *dev, int timeout_s) {
    pr_warn("%s unimplemented\n", __func__);
    return 0;
}

//////////////////////////////
///// MEMORY MANAGEMENT //////
//////////////////////////////


int hero_dev_l2_init(HeroDev *dev) {
    pr_trace("%s default\n", __func__);
    // Initialize L2 heap manager in the middle of the reserved memory range
    if (!l2_heap_manager) {
        if(!l2_heap_start_phy || !l2_heap_size) {
            pr_error("%s does not know where to put the heap manager\n", __func__);
            return -1;
        }
        pr_trace("Initializing o1heap at %p (%p) size %x\n", (void *) l2_heap_start_phy, (void *) l2_heap_start_virt, l2_heap_size);
        l2_heap_manager = o1heapInit((void *) l2_heap_start_virt, l2_heap_size, NULL, NULL);
        if (l2_heap_manager == NULL) {
            pr_error("Failed to initialize L2 heap manager.\n");
            return -ENOMEM;
        } else {
            pr_debug("Allocated L2 heap manager at %p.\n", l2_heap_manager);
        }
    } else {
        pr_warn("%s is already initialized\n", __func__);
    }
    return 0;
}

int hero_dev_l3_init(HeroDev *dev) {
    pr_trace("%s default\n", __func__);
    // Initialize L2 heap manager in the middle of the reserved memory range
    if (!l3_heap_manager) {
        if(!l3_heap_start_phy || !l3_heap_size) {
            pr_error("%s does not know where to put the heap manager\n", __func__);
            return -1;
        }
        pr_trace("Initializing o1heap at %p (%p) size %lx\n", (void *)(l3_heap_start_phy), (void *)(l3_heap_start_virt), l3_heap_size);
        l3_heap_manager = o1heapInit((void *)(l3_heap_start_virt), l3_heap_size, NULL, NULL);
        if (l3_heap_manager == NULL) {
            pr_error("Failed to initialize L3 heap manager.\n");
            return -ENOMEM;
        } else {
            pr_debug("Allocated L3 heap manager at %p.\n", l3_heap_manager);
        }
    } else {
        pr_warn("%s is already initialized\n", __func__);
    }
    return 0;
}

uintptr_t hero_dev_l2_malloc(HeroDev *dev, unsigned size_b, uintptr_t *p_addr) {
    pr_trace("%p %llx\n", l2_heap_manager, size_b);
    void *result = o1heapAllocate(l2_heap_manager, size_b);
    *p_addr = (void *) result - l2_heap_start_virt + l2_heap_start_phy;
    pr_trace("%s Allocated %u bytes at %lx (%p)\n", __func__, size_b, (void *) result - l2_heap_start_virt + l2_heap_start_phy, result);
    return result;
}

uintptr_t hero_dev_l3_malloc(HeroDev *dev, unsigned size_b, uintptr_t *p_addr) {
    pr_trace("%s default\n", __func__);
    void *result = o1heapAllocate(l3_heap_manager, size_b);
    *p_addr = (void *) result - l3_heap_start_virt + l3_heap_start_phy;
    pr_trace("%s Allocated %u bytes at %lx (%p)\n", __func__, size_b, (void *) result - l3_heap_start_virt + l3_heap_start_phy, result);
    return result;
}

void hero_dev_l2_free(HeroDev *dev, uintptr_t v_addr, uintptr_t p_addr) {
    pr_trace("%p - %p\n", l2_heap_manager, v_addr);
    o1heapFree(l2_heap_manager, v_addr);
}

void hero_dev_l3_free(HeroDev *dev, uintptr_t v_addr, uintptr_t p_addr) {
    pr_trace("%p - %p\n", l3_heap_manager, v_addr);
    o1heapFree(l3_heap_manager, v_addr);
}

int hero_dev_dma_xfer(const HeroDev *dev, uintptr_t addr_l3,
                      uintptr_t addr_pulp, size_t size_b, int host_read) {
    pr_warn("%s unimplemented\n", __func__);
    return 0;
}

__attribute__((weak)) uintptr_t hero_host_l3_malloc(HeroDev *dev, unsigned size_b, uintptr_t *p_addr) {
    pr_warn("%s unimplemented\n", __func__);
    return NULL;
}

__attribute__((weak)) uintptr_t hero_iommu_map_virt(HeroDev *dev, unsigned size_b, void *v_addr) {
    pr_warn("%s unimplemented\n", __func__);
    return 0;
}

__attribute__((weak)) int hero_iommu_map_virt_to_phys(HeroDev *dev, unsigned size_b, void *v_addr, uintptr_t p_addr) {
    pr_warn("%s unimplemented\n", __func__);
    return 0;
}

// TODO: Add both to device tree
#define ZICBOM_BLOCK_SZ 16
#define CACHE_SIZE 32768

void hero_flush_range(unsigned long base, unsigned long len) {
  len = len > CACHE_SIZE ? CACHE_SIZE : len;
  unsigned long p = (unsigned long)base & ~(unsigned long)(ZICBOM_BLOCK_SZ - 1);
  unsigned long e = ((unsigned long)base + len + ZICBOM_BLOCK_SZ - 1) &
                ~(unsigned long)(ZICBOM_BLOCK_SZ - 1);
  asm volatile("bgeu %[p], %[e], 2f\n\t"
               "1:\n\t"
               "cbo.flush (%[p])\n\t"
               "addi %[p], %[p], %[step]\n\t"
               "bltu %[p], %[e], 1b\n"
               "2:"
               : [p] "+&r"(p)
               : [e] "r"(e), [step] "I"(ZICBOM_BLOCK_SZ)
               : "memory");
}

void hero_inval_range(unsigned long base, unsigned long len) {
  len = len > CACHE_SIZE ? CACHE_SIZE : len;
  unsigned long p = (unsigned long)base & ~(unsigned long)(ZICBOM_BLOCK_SZ - 1);
  unsigned long e = ((unsigned long)base + len + ZICBOM_BLOCK_SZ - 1) &
                ~(unsigned long)(ZICBOM_BLOCK_SZ - 1);

  asm volatile("bgeu %[p], %[e], 2f\n\t"
               "1:\n\t"
               "cbo.inval (%[p])\n\t"
               "addi %[p], %[p], %[step]\n\t"
               "bltu %[p], %[e], 1b\n"
               "2:"
               : [p] "+&r"(p)
               : [e] "r"(e), [step] "I"(ZICBOM_BLOCK_SZ)
               : "memory");
}

void hero_clean_range(unsigned long base, unsigned long len) {
    len = len > CACHE_SIZE ? CACHE_SIZE : len;
    unsigned long p = (unsigned long)base & ~(unsigned long)(ZICBOM_BLOCK_SZ - 1);
    unsigned long e = ((unsigned long)base + len + ZICBOM_BLOCK_SZ - 1) &
                  ~(unsigned long)(ZICBOM_BLOCK_SZ - 1);
  
    asm volatile("bgeu %[p], %[e], 2f\n\t"
                 "1:\n\t"
                 "cbo.clean (%[p])\n\t"
                 "addi %[p], %[p], %[step]\n\t"
                 "bltu %[p], %[e], 1b\n"
                 "2:"
                 : [p] "+&r"(p)
                 : [e] "r"(e), [step] "I"(ZICBOM_BLOCK_SZ)
                 : "memory");
  }
  