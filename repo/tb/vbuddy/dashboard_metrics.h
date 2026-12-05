#pragma once
#include <cstdint>

// Sample once per CPU cycle after reset, on the same edge as the benchmark.
struct DashboardMetrics {
    uint64_t cycles = 0, instructions = 0, loads = 0, misses = 0, mispredicts = 0;

    template<class Root>
    void sample(const Root& root) {
        ++cycles;
        // Flush/reset injects an ADDI x0,x0,0 with a cleared PC+4.
        // A genuine software NOP still carries the program address.
        if (!root.top__DOT__core0__DOT__StallE && root.top__DOT__core0__DOT__PCPlus4E) {
            if (root.top__DOT__core0__DOT__RegWriteE || root.top__DOT__core0__DOT__MemWriteE ||
                root.top__DOT__core0__DOT__BranchE)
                ++instructions;
            if (root.top__DOT__core0__DOT__MispredictE)
                ++mispredicts;
        }
        if (root.top__DOT__core0__DOT__MemReadM && !root.top__DOT__ReadReq) ++loads;
        if (root.top__DOT__ReadDone) ++misses;
    }

    unsigned cpiHundredths() const { return instructions ? (100 * cycles) / instructions : 0; }
    unsigned hitLights() const {
        // A refill can complete a cycle before its load is counted.
        return loads > misses ? (8 * (loads - misses)) / loads : 0;
    }
};
