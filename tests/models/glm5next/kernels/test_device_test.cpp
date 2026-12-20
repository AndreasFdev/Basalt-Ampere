#include "test_device.hpp"

#include <cstdio>

namespace {

struct FakeCuda {
    cudaError_t count_error = cudaSuccess;
    cudaError_t properties_error = cudaSuccess;
    cudaError_t set_error = cudaSuccess;
    int count = 0;
    int major[2] = {};
    int selected = -1;
} fake;

int failures = 0;

void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

}  // namespace

cudaError_t cudaGetDeviceCount(int* count) {
    *count = fake.count;
    return fake.count_error;
}

cudaError_t cudaGetDeviceProperties(cudaDeviceProp* prop, int device) {
    prop->major = fake.major[device];
    return fake.properties_error;
}

cudaError_t cudaSetDevice(int device) {
    fake.selected = device;
    return fake.set_error;
}

const char* cudaGetErrorString(cudaError_t) { return "injected CUDA error"; }

int main() {
    using basalt::tests::glm5next::select_test_device;

    check(select_test_device() == 77, "zero devices skip");
    fake.count_error = cudaErrorNoDevice;
    check(select_test_device() == 77, "cudaErrorNoDevice skips");
    fake.count_error = cudaErrorUnknown;
    check(select_test_device() == 1, "device count error fails");

    fake = {};
    fake.count = 1;
    fake.major[0] = 8;
    check(select_test_device() == 77 && fake.selected == -1, "SM86 skips without selection");
    fake.properties_error = cudaErrorUnknown;
    check(select_test_device() == 1, "device properties error fails");

    fake = {};
    fake.count = 2;
    fake.major[0] = 8;
    fake.major[1] = 12;
    check(select_test_device() == 0 && fake.selected == 1, "selects SM12 after SM86");
    fake.selected = -1;
    fake.set_error = cudaErrorUnknown;
    check(select_test_device() == 1 && fake.selected == 1, "device selection error fails");

    return failures == 0 ? 0 : 1;
}
