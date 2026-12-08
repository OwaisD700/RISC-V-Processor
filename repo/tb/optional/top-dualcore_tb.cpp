/*
 *  Dual-core tests: VFLAGS="-GN_CORES=2" ./doit.sh optional/top-dualcore_tb.cpp
 *  Kept out of tests/ because core 0 waits for core 1 so it would hang on one core
 */

#include "../tests/cpu_testbench.h"

#define CYCLES 20000

// two cores add to the same counter, no add may get lost
TEST_F(CpuTestbench, AmoCounterTest)
{
    setupTest("amo_counter");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 200u);
}