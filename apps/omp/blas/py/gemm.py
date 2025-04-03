import numpy as np
import time
import os


import perf

np.random.seed(0)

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
    print("gemm-%u-%u-%u"%(m,n,k))
    # a = np.array([[i for i in range(n)] for j in range(n)], dtype=np.float64)
    # b = np.array([[1 for i in range(n)] for j in range(n)], dtype=np.float64)

    a = np.random.random((m,k))
    if trans_a:
        a = np.random.random((k,m))

    b = np.random.random((k,n))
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
    os.environ["OPENBLAS_USE_HERO"] = "1"
    c = gemm(a,b)
    t1 = time.time()
    os.environ["OPENBLAS_USE_HERO"] = ""
    t2 = time.time()
    d = gemm(a,b)
    
    t3 = time.time()
    print("Snitch: %f %u"%((t1-t0), (t1-t0)*50e6))
    print("Host: %f %u"%(t3-t2, (t3-t2)*50e6))
    print(f"Speedup (Dev/Host): {(t3-t2)/(t1-t0):.5f}")
    if not np.allclose(c, d, rtol=1e-05, atol=1e-08, equal_nan=False): 
        print("RESULT DO NOT MATCH"); #sys.exit(1)
    else: print("Result match")
    return a, b, c, d




hero_init()

os.environ["HERO_USE_IOMMU"] = ""

# for n in [4, 8, 16, 32, 64, 128, 256]:
for n in [4]:

    a,b,c,d = gemm(n,n-2,n-1, True, False)
    a,b,c,d = gemm(n,n-2,n-1, False, True)
    a,b,c,d = gemm(n,n-2,n-1, True, True)
    a,b,c,d = gemm(n,n-2,n-1, False, False)
    # print(f"a:\n{a}")
    # print(f"b:\n{b}")
    # print(f"snitch res:\n{c}")
    # print(f"host res:\n{d}")
    # print(np.isclose(c, d, rtol=1e-05, atol=1e-08, equal_nan=False))

print("Export timestamps")

perf.print_perf_cycles_dev()


