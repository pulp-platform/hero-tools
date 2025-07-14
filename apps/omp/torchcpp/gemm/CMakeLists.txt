cmake_minimum_required(VERSION 3.18 FATAL_ERROR)
project(gemm)

find_package(Torch REQUIRED)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${TORCH_CXX_FLAGS}")

add_executable(gemm gemm.cpp)
target_link_libraries(gemm "${TORCH_LIBRARIES}")
set(HERO_LIBS "/scratch/msc25f15/hero-tools/cva6-sdk/rootfs/usr/lib")
target_link_libraries(gemm "${HERO_LIBS}/libhero_carfield_snitch_cluster.so" "${HERO_LIBS}/libomp.so" "${HERO_LIBS}/libomptarget.so")
set_property(TARGET gemm PROPERTY CXX_STANDARD 17)
