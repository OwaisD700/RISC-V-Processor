/*
 *  Benchmark for the binc row: cycles until a0 first holds its final value
 *  VFLAGS="-GBINC_EN=1 -Wno-WIDTH" ./doit.sh optional/top-benchmark-binc_tb.cpp
 *  Kept out of tests/ because 5_pdf_binc needs binc switched on
 */

#include <iostream>

#include "../tests/cpu_testbench.h"
#include "Vdut___024root.h" // lets the test read wires inside top and core0

#define CYCLES 3000000

class BincBenchmarkTestbench : public CpuTestbench
{
protected:
    int misses = 0;
    int mispredicts = 0;

    // same counting as top-benchmark_tb.cpp
    int cyclesToResult()
    {
        int lastChange = 0;
        int missesSoFar = 0;
        int mispredictsSoFar = 0;
        uint32_t last = top_->a0;
        for (int i = 1; i <= CYCLES; i++)
        {
            runSimulation(1);
            if (top_->rootp->top__DOT__ReadDone) // one line fetched = one miss
                missesSoFar++;
            // MispredictE stays high while E is stalled so only count it once
            if (top_->rootp->top__DOT__core0__DOT__MispredictE && !top_->rootp->top__DOT__core0__DOT__MemBusyM)
                mispredictsSoFar++;
            if (top_->a0 != last)
            {
                last = top_->a0;
                lastChange = i;
                misses = missesSoFar;
                mispredicts = mispredictsSoFar;
            }
        }
        return lastChange;
    }
};

TEST_F(BincBenchmarkTestbench, PdfGaussian)
{
    setupTest("5_pdf_binc");
    setData("reference/gaussian.mem");
    initSimulation();
    int cycles = cyclesToResult();
    std::cout << "BENCH 5_pdf_binc gaussian " << cycles << " cycles, " << misses << " misses, " << mispredicts << " mispredicts" << std::endl;
    EXPECT_EQ(top_->a0, 15363u);
}

TEST_F(BincBenchmarkTestbench, PdfTriangle)
{
    setupTest("5_pdf_binc");
    setData("reference/triangle.mem");
    initSimulation();
    int cycles = cyclesToResult();
    std::cout << "BENCH 5_pdf_binc triangle " << cycles << " cycles, " << misses << " misses, " << mispredicts << " mispredicts" << std::endl;
    EXPECT_EQ(top_->a0, 39404u);
}