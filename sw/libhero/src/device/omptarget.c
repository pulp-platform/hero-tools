#include <inttypes.h>
// TODO Use ifdef here
#include "encoding.h"
#ifdef __HERO_CARFIELD_SPATZ_CLUSTER
#include "spatz_runtime.h"
#include "../host/carfield/spatz_cluster.h"
#endif
#ifdef __HERO_CARFIELD_SNITCH_CLUSTER
#include "snitch_runtime.h"
#include "../host/carfield/snitch_cluster.h"
#endif
#include "sw_mailbox.h"
#include "printf.h"


void _putchar(char byte) {
    //*(volatile char *)(0x3002000) = byte;
    snrt_putchar((uint32_t)byte);
}

extern volatile uint8_t l1_alloc_base;
const uint32_t __attribute__((section(".init_l1"))) *l1_alloc_base_ptr = (uint32_t *) &l1_alloc_base;
extern volatile uint32_t jump_address;
const uint32_t __attribute__((section(".init_l1"))) *jump_address_ptr  = (uint32_t *) &jump_address;
extern volatile uint32_t scratch_reg;
const uint32_t __attribute__((section(".init_l1"))) *scratch_reg_ptr   = (uint32_t *) &scratch_reg;


volatile uint32_t lock __attribute__ ((section(".noinit_l1")));
volatile uint32_t printlock __attribute__ ((section(".noinit_l1")));
static volatile uint32_t quit __attribute__ ((section(".noinit_l1")));

volatile void (*offloadFn)(uint64_t) __attribute__ ((section(".noinit_l1")));
volatile uint64_t offloadArgs __attribute__ ((section(".noinit_l1")));


// Create a structure to store the performance counters reported by the device. 
// This is then returned by the offload manager to the host over the mailbox.
struct PerfCyclesDev {
    uint32_t tot;
    uint32_t dma;
    uint32_t issue;
    uint32_t compute;
};

volatile struct PerfCyclesDev __attribute__ ((section(".noinit_l1"))) perf_cycles_dev = {0, 0, 0, 0};

static int gomp_offload_manager(uint32_t core_idx) {

  uint32_t cmd = (uint32_t)NULL;
  uint32_t data;
  unsigned nbOffloadRabMissHandlers = 0x0;
  uint32_t offload_rab_miss_sync = 0x0U;
  int cycles = 0, dma_wait_cycles = 0;
  uint32_t issue_fpu, dma_busy;

  while (1) {
    if(core_idx == 0) {
        mailbox_read((unsigned int *)&cmd, 1);
        //printf("\n\rReceived command: %x\n\r", cmd);
        cycles = read_csr(mcycle);
        if (MBOX_DEVICE_STOP == cmd) {
            quit = 1;
            // Wake up the other cores (pre offload barrier)
            pulp_barrier();
            break;
        } else if (MBOX_DEVICE_LOGLVL == cmd) {
            mailbox_read((unsigned int *)&data, 1);
            continue;
        } else if (MBOX_DEVICE_START != cmd) {
            break;
        }
        mailbox_read((unsigned int *)&offloadFn, 1);
        mailbox_read((unsigned int *)&offloadArgs, 1);
        mailbox_read((unsigned int *)&nbOffloadRabMissHandlers, 1);
        //printf("offloadFn: %p\n\r", offloadFn);
        //printf("offloadArgs: %p\n\r", offloadArgs);
        //printf("nbOffloadRabMissHandlers: %d\n\r", nbOffloadRabMissHandlers);

        if (offloadArgs != 0x0) {
        }
        cycles = read_csr(mcycle);
        dma_wait_cycles = 0;

    }

    pulp_barrier();

    if(quit)
        break;

    offloadFn(offloadArgs);

    pulp_barrier();

    if(core_idx == 0) {
        // printf("\n\rperf cycles: %d\n\r", perf_cycles_tot);
        //printf("finito\n\r");
        mailbox_write(MBOX_DEVICE_DONE);
        cycles = read_csr(mcycle) - cycles;
        mailbox_write(cycles);
        mailbox_write(dma_wait_cycles);
        mailbox_write(perf_cycles_dev.tot);
        mailbox_write(perf_cycles_dev.dma);
        mailbox_write(perf_cycles_dev.issue);
        mailbox_write(perf_cycles_dev.compute);
    }
  }
    //exit here
    // CORRECT
  return 0;
}

int main() {
    uint32_t core_idx = pulp_get_core_id();
    int err = 0;

    if(is_dma_core()) {
        lock = 0;
        printlock = 0;
        quit = 0;
        car_mboxes = (volatile void *)0x40000000;
        //struct l3_layout *l3l_ptr = (struct l3_layout *)(car_mboxes + CARFIELD_MBOX_HOST_2_SPATZ_0_LETTER_0);
        g_a2h_rb =   (struct ring_buf*)0;
        
        g_h2a_mbox = (struct ring_buf*)(*(uint32_t *)(car_mboxes + CARFIELD_MBOX_HOST_2_SPATZ_0_LETTER_0));
        g_a2h_mbox = (struct ring_buf*)(*(uint32_t *)(car_mboxes + CARFIELD_MBOX_HOST_2_SPATZ_0_LETTER_1));
        
        //printf("Core %d a2h_mbox: %p\n\r", core_idx, g_a2h_mbox);
        //printf("Core %d h2a_mbox: %p\n\r", core_idx, g_h2a_mbox);
    }

    pulp_barrier();
    gomp_offload_manager(core_idx);

    return 0;
}
