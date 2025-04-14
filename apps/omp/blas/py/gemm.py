import numpy as np
import time
import os
# import pandas as pd

import perf

np.random.seed(0)

LOG_PATH = "/scratch/msc25f15/measurements/"

def hero_init():
    # Initialize hero
    print("Initializing hero")
    os.environ["OPENBLAS_USE_HERO"] = "1"
    a = np.random.rand(16)
    b = np.random.rand(16)
    test = np.dot(a,b)
    print("Done")

def gemm_nn(a,b):
    return a @ b
def gemm_nt(a,b):
    return a @ b.T
def gemm_tn(a,b):
    return a.T @ b
def gemm_tt(a,b):
    return a.T @ b.T


# m = rows res, n = cols of res, k = inner dimension
def gemm(m,n,k, trans_a:bool=False, trans_b:bool=False):
    print("gemm-%u-%u-%u-ta:%u-tb:%u"%(m,n,k,trans_a, trans_b))
    # a = np.array([[i for i in range(n)] for j in range(n)], dtype=np.float64)
    # b = np.array([[1 for i in range(n)] for j in range(n)], dtype=np.float64)

    a = np.random.random((m,k))
    if trans_a:
        a = np.random.random((k,m))
    # a = np.array([[i+j*n for i in range(n,0,-1)] for j in range(n-1,-1,-1)], dtype=np.float64)
    # a = np.array([[i+j*n for i in range(1,k+1)] for j in range(0,m)], dtype=np.float64)    
    # a = np.identity(m, dtype=np.float64)
    b = np.random.random((k,n))
    # b = np.ones((k,n), dtype=np.float64)
    # b = np.identity(k, dtype=np.float64)
    if trans_b:
        b = np.random.random((n,k))

    gemm = gemm_nn
    if trans_a and trans_b:
        gemm = gemm_tt
    if trans_a and not trans_b:
        gemm = gemm_tn
    if not trans_a and trans_b:
        gemm = gemm_nt

    t0 = time.time()
    os.environ["OPENBLAS_USE_HERO"] = ""
    c = gemm(a,b)
    t1 = time.time()
    os.environ["OPENBLAS_USE_HERO"] = ""
    t2 = time.time()
    d = gemm(a,b)
    t3 = time.time()

    device_time = t1 - t0
    host_time = t3 - t2
    err = False
    print("Snitch: %f %u"%(device_time, device_time*50e6))
    print("Host: %f %u"%(host_time, host_time*50e6))
    print(f"Speedup (Dev/Host): {host_time/device_time:.5f}")
    if not np.allclose(c, d, rtol=1e-05, atol=1e-08, equal_nan=False): 
        print("RESULT DO NOT MATCH"); #sys.exit(1)
        err = True
    else: print("Result match")
    return a, b, c, d, device_time, host_time, err



def main():

    hero_init()

    os.environ["HERO_USE_IOMMU"] = ""

    log_columns_host = ["m", "n", "k", "transa", "transb", "dev_time", "host_time"]
    log_columns_device = ["tot", "dma", "issue", "compute"]
    log_columns = log_columns_host.copy()
    log_columns.extend(log_columns_device)

    host_measurements = []
    logfile = os.path.join(LOG_PATH, "gemm.csv")
    with open(logfile, "w") as f:
        f.write(",".join(log_columns) + "\n")

    gemm(8, 8, 8, False, False) # Warump gemm. The host is significantly slower on first run (factor ~2x)
    error = 0
    # for m_ in [4, 8, 16, 32, 64, 128, 256, 512]:
    for m_ in [256]:
        m = m_
        n = m_
        k = m_

        a,b,c,d,dev_time,host_time, err = gemm(m,n,k, True, False)
        error += err
        host_measurements.append((m, n, k, True, False, dev_time, host_time))
        a,b,c,d,dev_time,host_time, err = gemm(m,n,k, False, True)
        error += err
        host_measurements.append((m, n, k, False, True, dev_time, host_time))
        a,b,c,d,dev_time,host_time, err = gemm(m,n,k, True, True)
        error += err
        host_measurements.append((m, n, k, True, True, dev_time, host_time))
        a,b,c,d,dev_time,host_time, err = gemm(m,n,k, False, False)
        error += err
        host_measurements.append((m, n, k, False, False, dev_time, host_time))
        # print(f"a:\n{a}")
        # print(f"b:\n{b}")
        # print(f"snitch res:\n{c}")
        # print(f"host res:\n{d}")
        # print(np.isclose(c, d, rtol=1e-05, atol=1e-08, equal_nan=False))
        

    print("Export timestamps")

    device_cycles = perf.get_perf_cycles_dev()
    perf.print_perf_cycles_dev(native=True)

    # The first 2 are from the init and the third one is the warmup gemm
    dev_cycles_measurements = []
    for dev_cycle in device_cycles[3:]:
        dev_cycles_measurements.append((dev_cycle.tot, dev_cycle.dma, dev_cycle.issue, dev_cycle.compute))
    
    with open(logfile, "a") as f:
        for i, host_measurement in enumerate(host_measurements):
            dev_cycles = dev_cycles_measurements[i]
            f.write(",".join([str(x) for x in (host_measurement + dev_cycles)]) + "\n")


    print(f"Total errors: {error}")
        

if __name__ == "__main__":
    main()

