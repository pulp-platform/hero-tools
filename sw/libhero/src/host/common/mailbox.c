// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Cyril Koenig <cykoenig@iis.ee.ethz.ch>

#include <errno.h>
#include <stdint.h>

#include "libhero/host/debug.h"
#include "libhero/host/hero_api.h"

#include "common/ringbuf.h"
#include "host/common/mailbox.h"

int hero_dev_alloc_mboxes(HeroDev *dev) {
    pr_trace("%s default\n", __func__);

    // Alloc ringbuf structure
    dev->mboxes.h2a_mbox = (volatile struct ring_buf *)hero_dev_l2_malloc(
        dev, sizeof(struct ring_buf), &dev->mboxes.h2a_mbox_mem.p_addr);
    if (!dev->mboxes.h2a_mbox) {
        return ENOMEM;
    }
    // Alloc data array for ringbuf
    {
        uintptr_t data_p;
        dev->mboxes.h2a_mbox->prod.data_v =
            hero_dev_l2_malloc(dev, sizeof(uint32_t) * 16, &data_p);
        if (!dev->mboxes.h2a_mbox->prod.data_v) {
            return ENOMEM;
        }
        dev->mboxes.h2a_mbox->prod.data_p = data_p;
    }

    // Same for the accel2host mailbox
    dev->mboxes.a2h_mbox = (volatile struct ring_buf *)hero_dev_l2_malloc(
        dev, sizeof(struct ring_buf), &dev->mboxes.a2h_mbox_mem.p_addr);
    if (!dev->mboxes.a2h_mbox) {
        return ENOMEM;
    }
    {
        uintptr_t data_p;
        dev->mboxes.a2h_mbox->prod.data_v =
            hero_dev_l2_malloc(dev, sizeof(uint32_t) * 16, &data_p);
        if (!dev->mboxes.a2h_mbox->prod.data_v) {
            return ENOMEM;
        }
        dev->mboxes.a2h_mbox->prod.data_p = data_p;
    }

    // Same for the rb mailbox
    dev->mboxes.rb_mbox = (volatile struct ring_buf *)hero_dev_l2_malloc(
        dev, sizeof(struct ring_buf), &dev->mboxes.rb_mbox_mem.p_addr);
    if (!dev->mboxes.rb_mbox) {
        return ENOMEM;
    }
    {
        uintptr_t data_p;
        dev->mboxes.rb_mbox->prod.data_v =
            hero_dev_l2_malloc(dev, sizeof(uint32_t) * 16, &data_p);
        if (!dev->mboxes.rb_mbox->prod.data_v) {
            return ENOMEM;
        }
        dev->mboxes.rb_mbox->prod.data_p = data_p;
    }

    rb_init(dev->mboxes.a2h_mbox, 16, sizeof(uint32_t));
    rb_init(dev->mboxes.h2a_mbox, 16, sizeof(uint32_t));
    rb_init(dev->mboxes.rb_mbox, 16, sizeof(uint32_t));

    hero_flush_range(dev->mboxes.a2h_mbox->prod.data_v,
                     dev->mboxes.a2h_mbox->prod.size *
                         dev->mboxes.a2h_mbox->prod.element_size);
    hero_flush_range((unsigned long)dev->mboxes.a2h_mbox, sizeof(struct ring_buf));
    hero_flush_range(dev->mboxes.h2a_mbox->prod.data_v,
                     dev->mboxes.h2a_mbox->prod.size *
                         dev->mboxes.h2a_mbox->prod.element_size);
    hero_flush_range((unsigned long)dev->mboxes.h2a_mbox, sizeof(struct ring_buf));
    hero_flush_range(dev->mboxes.rb_mbox->prod.data_v,
                     dev->mboxes.rb_mbox->prod.size *
                         dev->mboxes.rb_mbox->prod.element_size);
    hero_flush_range((unsigned long)dev->mboxes.rb_mbox, sizeof(struct ring_buf));

    return 0;
}

int hero_dev_free_mboxes(HeroDev *dev) {
    pr_trace("%s default\n", __func__);

    hero_dev_l2_free(dev, dev->mboxes.h2a_mbox->prod.data_v, 0);
    hero_dev_l2_free(dev, (uintptr_t)dev->mboxes.h2a_mbox, 0);

    hero_dev_l2_free(dev, dev->mboxes.a2h_mbox->prod.data_v, 0);
    hero_dev_l2_free(dev, (uintptr_t)dev->mboxes.a2h_mbox, 0);

    hero_dev_l2_free(dev, dev->mboxes.rb_mbox->prod.data_v, 0);
    hero_dev_l2_free(dev, (uintptr_t)dev->mboxes.rb_mbox, 0);

    return 0;
}

int hero_dev_mbox_read(const HeroDev *dev, uint32_t *buffer, size_t n_words) {
    pr_trace("%s default\n", __func__);
    int ret, retry = 0;
    while (n_words--) {
        do {
        // If this region is cached and no cache coherency, need a fence
#ifndef HOST_COHERENT_IO
            hero_inval_range(dev->mboxes.a2h_mbox->prod.data_v,
                             dev->mboxes.a2h_mbox->prod.size *
                                 dev->mboxes.a2h_mbox->prod.element_size);
            hero_inval_range((unsigned long)&dev->mboxes.a2h_mbox->prod.head,
                             sizeof(dev->mboxes.a2h_mbox->prod.head));
#endif
            ret = rb_host_get(dev->mboxes.a2h_mbox, &buffer[n_words]);
            if (ret) {
                if (++retry == 100)
                    pr_warn("high retry on mbox read()\n");
                // For now avoid sleep that creates context switch
                for (int i = 0; i < HOST_MBOX_CYCLES; i++) {
                    asm volatile("nop");
                }
            } else {
#ifndef HOST_COHERENT_IO
                hero_flush_range((unsigned long)&dev->mboxes.a2h_mbox->cons.tail,
                                 sizeof(dev->mboxes.a2h_mbox->cons.tail));
#endif
            }
        } while (ret);
    }

    return 0;
}

int hero_dev_mbox_write(HeroDev *dev, uint32_t word) {
    pr_trace("%s default\n", __func__);
    int ret, retry = 0;
    do {
        // If this region is cached and no cache coherency, need a fence
#ifndef HOST_COHERENT_IO
        hero_inval_range((unsigned long)&dev->mboxes.h2a_mbox->cons.tail,
                         sizeof(dev->mboxes.h2a_mbox->cons.tail));
#endif
        ret = rb_host_put(dev->mboxes.h2a_mbox, &word);
        if (ret) {
            if (++retry == 100)
                pr_warn("high retry on mbox write()\n");
            // For now avoid sleep that creates context switch
            for (int i = 0; i < HOST_MBOX_CYCLES; i++) {
                asm volatile("nop");
            }
        }
    } while (ret);
#ifndef HOST_COHERENT_IO
    hero_flush_range(dev->mboxes.h2a_mbox->prod.data_v,
                     dev->mboxes.h2a_mbox->prod.size *
                         dev->mboxes.h2a_mbox->prod.element_size);
    hero_flush_range((unsigned long)&dev->mboxes.h2a_mbox->prod.head,
                     sizeof(dev->mboxes.h2a_mbox->prod.head));
#endif

    return ret;
}
