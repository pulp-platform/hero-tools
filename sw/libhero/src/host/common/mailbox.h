// Copyright 2024 ETH Zurich and University of Bologna.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Cyril Koenig <cykoenig@iis.ee.ethz.ch>

#pragma once

#include "libhero/host/hero_api.h"

int hero_dev_alloc_mboxes(HeroDev *dev);
int hero_dev_free_mboxes(HeroDev *dev);
