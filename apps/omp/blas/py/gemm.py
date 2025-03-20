import numpy as np
import time
import os
import sys
from datetime import datetime

np.random.seed(0)

def hero_init():
    # Initialize hero
    print("Initializing hero")
    os.environ["OPENBLAS_USE_HERO"] = "1"
    a = np.random.rand(16)
    b = np.random.rand(16)
    test = np.dot(a,b)
    print("Done")

def gemm(n):
    print("gemm-%u-%u-%u"%(n,n,n))
    a = np.array([[i for i in range(n)] for j in range(n)], dtype=np.float64)
    b = np.array([[1 for i in range(n)] for j in range(n)], dtype=np.float64)
    a = np.random.random((n,n))
    b = np.random.random((n,n))
    t0 = time.time()
    os.environ["OPENBLAS_USE_HERO"] = "1"
    c = a @ b
    t1 = time.time()
    os.environ["OPENBLAS_USE_HERO"] = ""
    t2 = time.time()
    d = b @ a.T
    t3 = time.time()
    print("Snitch: %f %u"%((t1-t0), (t1-t0)*50e6))
    print("CVA6: %f %u"%(t3-t2, (t3-t2)*50e6))
    if not np.allclose(c, d, rtol=1e-05, atol=1e-08, equal_nan=False): print("RESULT DO NOT MATCH"); #sys.exit(1)
    else: print("Result match")
    return a, b, c, d

hero_init()

os.environ["HERO_USE_IOMMU"] = ""

for n in [8, 16, 32, 64, 128, 256]:
    _,_,_,_ = gemm(n)

print("Export timestamps")
