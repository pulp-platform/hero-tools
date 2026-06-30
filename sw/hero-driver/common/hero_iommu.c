// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: GPL-2.0 OR Apache-2.0
//
// Cyril Koenig <cykoenig@iis.ee.ethz.ch>

#include <linux/iommu.h>
#include <linux/mm.h>
#include <linux/scatterlist.h>
#include <linux/types.h>
#include <linux/version.h>
#include "hero_iommu.h"

#define HERO_IOMMU_MIRROR_OFFSET 0x200000000ULL

int hero_iommu_region_add(struct iommu_domain *iommu_domain,
                          struct list_head *iommu_region_list, u64 user_addr, u64 iova,
                          u64 length) {
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 5, 0)
    int ret;
    unsigned long i, nr_pages = length >> PAGE_SHIFT;
    struct page **pages;
    struct sg_table sgt;
    struct scatterlist *sg;
    ssize_t mapped;

    if (user_addr & ~PAGE_MASK || length & ~PAGE_MASK || iova & ~PAGE_MASK) {
        pr_err("unaligned address or size (%llx %llx %llx)\n", user_addr, length,
               iova);
        return -EINVAL;
    }

    if (nr_pages == 0)
        return -EINVAL;

    pages = kcalloc(nr_pages, sizeof(struct page *), GFP_KERNEL);
    if (!pages) {
        pr_err("no memory available\n\r");
        return -ENOMEM;
    }

    ret = pin_user_pages_fast(user_addr, nr_pages, FOLL_WRITE, pages);
    if (ret < 0 || (unsigned long)ret < nr_pages) {
        pr_err("pin_pages failed (%d)\n", ret);
        if (ret > 0)
            unpin_user_pages(pages, ret);
        kfree(pages);
        return ret < 0 ? ret : -EFAULT;
    }

    ret = sg_alloc_table(&sgt, nr_pages, GFP_KERNEL);
    if (ret) {
        unpin_user_pages(pages, nr_pages);
        kfree(pages);
        return ret;
    }

    for_each_sg(sgt.sgl, sg, sgt.nents, i)
        sg_set_page(sg, pages[i], PAGE_SIZE, 0);

    mapped = iommu_map_sg(iommu_domain, iova, sgt.sgl, sgt.nents,
                          IOMMU_READ | IOMMU_WRITE, GFP_KERNEL);
    if (mapped < 0) {
        ret = mapped;
        goto err_free_sg;
    }
    if (mapped != length) {
        iommu_unmap(iommu_domain, iova, mapped);
        ret = -EFAULT;
        goto err_free_sg;
    }

    for (i = 0; i < nr_pages; i++) {
        ret = iommu_map(iommu_domain, iova + PAGE_SIZE * i + HERO_IOMMU_MIRROR_OFFSET,
                        page_to_phys(pages[i]) + HERO_IOMMU_MIRROR_OFFSET,
                        PAGE_SIZE, IOMMU_READ | IOMMU_WRITE, GFP_KERNEL);
        if (ret) {
            if (i > 0)
                iommu_unmap(iommu_domain, iova + HERO_IOMMU_MIRROR_OFFSET,
                            i * PAGE_SIZE);
            iommu_unmap(iommu_domain, iova, length);
            goto err_free_sg;
        }
    }

    sg_free_table(&sgt);

    // Add to the buffer list
    // struct hero_iommu_region_node *new =
    //     kmalloc(sizeof(struct hero_iommu_region_node), GFP_KERNEL);
    // new->data = kmalloc(sizeof(struct hero_iommu_region), GFP_KERNEL);
    // new->data->user_addr = user_addr;
    // new->data->length = length;
    // new->data->iova = user_addr;
    // list_add_tail(&new->list, iommu_region_list);
    kfree(pages);
    return nr_pages;

err_free_sg:
    sg_free_table(&sgt);
    unpin_user_pages(pages, nr_pages);
    kfree(pages);
    return ret;
#else
    return -EOPNOTSUPP;
#endif
}
