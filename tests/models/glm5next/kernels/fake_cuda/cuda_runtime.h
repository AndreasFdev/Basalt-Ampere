#pragma once

enum cudaError_t { cudaSuccess, cudaErrorNoDevice, cudaErrorUnknown };
struct cudaDeviceProp { int major; };

cudaError_t cudaGetDeviceCount(int* count);
cudaError_t cudaGetDeviceProperties(cudaDeviceProp* prop, int device);
cudaError_t cudaSetDevice(int device);
const char* cudaGetErrorString(cudaError_t error);
