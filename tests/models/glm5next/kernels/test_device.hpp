#pragma once

#include <cuda_runtime.h>

#include <cstdio>

namespace basalt::tests::glm5next {

inline int select_test_device() {
    int count = 0;
    cudaError_t error = cudaGetDeviceCount(&count);
    if (error == cudaErrorNoDevice || (error == cudaSuccess && count == 0)) {
        std::printf("SKIP: no CUDA device\n");
        return 77;
    }
    if (error != cudaSuccess) {
        std::fprintf(stderr, "FAIL: cudaGetDeviceCount: %s\n", cudaGetErrorString(error));
        return 1;
    }
    for (int device = 0; device < count; ++device) {
        cudaDeviceProp prop{};
        error = cudaGetDeviceProperties(&prop, device);
        if (error != cudaSuccess) {
            std::fprintf(stderr, "FAIL: cudaGetDeviceProperties(%d): %s\n", device, cudaGetErrorString(error));
            return 1;
        }
        if (prop.major != 12) continue;
        error = cudaSetDevice(device);
        if (error != cudaSuccess) {
            std::fprintf(stderr, "FAIL: cudaSetDevice(%d): %s\n", device, cudaGetErrorString(error));
            return 1;
        }
        return 0;
    }
    std::printf("SKIP: no sm_120 device\n");
    return 77;
}

}  // namespace basalt::tests::glm5next
