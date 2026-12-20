#include "kv_int8_graph_policy.hpp"

#include <cstdio>

int main() {
    using basalt::models::inkling2::test::graph_pdl_launches_ok;
    struct Case { bool compiled; int major; long launches; bool expected; };
    const Case cases[] = {
        {false, 8, 0, true}, {false, 8, 1, false},
        {false, 12, 0, true}, {false, 12, 1, false},
        {true, 8, 0, true}, {true, 8, 1, false},
        {true, 9, 0, false}, {true, 9, 1, true},
        {true, 12, 0, false}, {true, 12, 1, true},
        {true, 12, -1, false},
    };
    for (const Case& c : cases) {
        if (graph_pdl_launches_ok(c.compiled, c.major, c.launches) != c.expected) {
            std::fprintf(stderr, "FAIL: compiled=%d major=%d launches=%ld\n", c.compiled, c.major, c.launches);
            return 1;
        }
    }
    return 0;
}
