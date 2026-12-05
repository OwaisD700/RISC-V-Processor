#include <cstdint>
#include <iostream>

#include "../tests/cpu_testbench.h"

class MBenchmarkTestbench : public CpuTestbench
{
protected:
    void benchmark(const std::string &program, uint32_t expected)
    {
        setupTest(program);
        initSimulation();
        for (unsigned cycles = 1; cycles <= 2000; ++cycles) {
            runSimulation(1);
            if (top_->a0 == expected) {
                std::cout << "BENCH " << program << " " << cycles
                          << " cycles, a0=" << expected << '\n';
                runSimulation(12);
                EXPECT_EQ(top_->a0, expected);
                return;
            }
        }
        FAIL() << program << " timed out with a0=" << top_->a0
               << ", expected " << expected;
    }
};

TEST_F(MBenchmarkTestbench, MultiplyShiftAndAdd)
{
    benchmark("m_bench_mul_i", 12184515u);
}

TEST_F(MBenchmarkTestbench, MultiplyInstruction)
{
    benchmark("m_bench_mul_m", 12184515u);
}

TEST_F(MBenchmarkTestbench, DivideLongDivision)
{
    benchmark("m_bench_div_i", 12345u);
}

TEST_F(MBenchmarkTestbench, DivideInstruction)
{
    benchmark("m_bench_div_m", 12345u);
}
