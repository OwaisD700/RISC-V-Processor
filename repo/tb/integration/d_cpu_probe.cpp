// Independent core-0 counter check. The benchmark window ends at the last change to a0.
#include "Vtop.h"
#include "Vtop___024root.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

// Sample once per CPU cycle after reset, on the same edge as the benchmark.
struct ProbeCounters {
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

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const auto expected = std::stoul(argv[1]);
    const auto limit = std::stoul(argv[2]);
    VerilatedContext context;
    Vtop top{&context};

    // Match CpuTestbench::initSimulation/runSimulation's clock phase.
    top.clk = 1;
    top.rst = 1;
    top.trigger = 0;
    auto cycle = [&]() {
        top.eval();
        top.clk = !top.clk;
        top.eval();
        top.clk = !top.clk;
    };
    for (int i = 0; i < 10; ++i) cycle();
    top.rst = 0;

    ProbeCounters metrics, atResult;
    uint64_t executed = 0, wrongPredictions = 0, stores = 0, storesAtResult = 0;
    uint32_t last = top.a0;
    for (unsigned i = 0; i < limit; ++i) {
        cycle();
        const auto& r = *top.rootp;
        metrics.sample(r);
        // An EX bubble carries PC=0. All executable firmware lives at 0xbfc00000.
        // This instruction oracle does not use the probe's control-bit test.
        if (r.top__DOT__core0__DOT__PCE && !r.top__DOT__core0__DOT__StallE) {
            ++executed;
            const bool actual = r.top__DOT__core0__DOT__TakenE;
            const bool predicted = r.top__DOT__core0__DOT__PredTakenE;
            if (actual != predicted ||
                (actual && r.top__DOT__core0__DOT__TargetE != r.top__DOT__core0__DOT__PredTargetE))
                ++wrongPredictions;
        }
        if (executed != metrics.instructions || wrongPredictions != metrics.mispredicts) {
            std::cerr << "counter mismatch at cycle " << metrics.cycles << ": instructions "
                      << metrics.instructions << " vs " << executed << ", mispredicts "
                      << metrics.mispredicts << " vs " << wrongPredictions << '\n';
            return EXIT_FAILURE;
        }
        if (r.top__DOT__WriteDone) ++stores;
        if (top.a0 != last) {
            last = top.a0;
            atResult = metrics;
            storesAtResult = stores;
        }
    }
    if (top.a0 != expected || !atResult.cycles) {
        std::cerr << "a0 " << top.a0 << " (expected " << expected << ")\n";
        return EXIT_FAILURE;
    }
    std::cout << "RESULT " << atResult.cycles << ' ' << atResult.loads << ' '
              << atResult.misses << ' ' << storesAtResult << ' ' << atResult.instructions
              << ' ' << atResult.mispredicts << ' ' << atResult.cpiHundredths()
              << ' ' << atResult.hitLights() << '\n';
    top.final();
}
