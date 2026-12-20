#pragma once

namespace basalt::models::inkling2::test {

constexpr bool graph_pdl_launches_ok(bool compiled_with_pdl, int device_major, long launches) {
    return compiled_with_pdl && device_major >= 9 ? launches > 0 : launches == 0;
}

}  // namespace basalt::models::inkling2::test
