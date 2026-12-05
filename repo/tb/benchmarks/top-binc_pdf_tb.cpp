#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>

#include "Vtop.h"
#include "Vtop___024root.h"

// Match CpuTestbench's two half-steps so cycle counts compare with the normal benchmark.
static void cycle(Vtop &cpu)
{
    for (unsigned edge = 0; edge < 2; ++edge) {
        cpu.eval();
        cpu.clk = !cpu.clk;
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        std::cerr << "Usage: Vtop <cycle-count-output-file>\n";
        return 1;
    }
    std::array<unsigned, 256> expected{};
    std::ifstream input("data.hex");
    unsigned sample;
    do {
        if (!(input >> std::hex >> sample) || sample >= expected.size()) {
            std::cerr << "Invalid or exhausted Gaussian input before a bin reached 200\n";
            return 1;
        }
    } while (++expected[sample] != 200);

    // The original display loop sums bins 0 through 254. Check bin 255 separately below.
    const unsigned checksum = std::accumulate(expected.begin(), expected.end() - 1, 0u);
    if (checksum != 15363) {
        std::cerr << "Gaussian input has unexpected checksum " << checksum << '\n';
        return 1;
    }

    VerilatedContext context;
    Vtop cpu(&context);
    cpu.trigger = 0;
    cpu.rst = 1;
    cpu.clk = 1;
    for (unsigned i = 0; i < 10; ++i)
        cycle(cpu);
    cpu.rst = 0;

    unsigned cycles = 0;
    constexpr unsigned timeout = 1000000;
    while (cpu.a0 != checksum && cycles < timeout) {
        cycle(cpu);
        ++cycles;
    }
    if (cpu.a0 != checksum) {
        std::cerr << "PDF timed out after " << cycles << " cycles with a0=" << cpu.a0 << '\n';
        return 1;
    }

    const auto &bytes = cpu.rootp->top__DOT__main_mem_unit__DOT__mem;
    for (unsigned bin = 0; bin < expected.size(); ++bin) {
        const unsigned actual = bytes[0x100 + bin];
        if (actual != expected[bin]) {
            std::cerr << "Histogram bin " << bin << ": expected " << expected[bin]
                      << ", got " << actual << '\n';
            return 1;
        }
    }
    cpu.final();
    std::cout << "a0=" << checksum << ", all 256 Gaussian bins match, "
              << cycles << " cycles\n";
    std::ofstream result(argv[1]);
    result << cycles << '\n';
    result.close();
    return result.fail() ? 1 : 0;
}
