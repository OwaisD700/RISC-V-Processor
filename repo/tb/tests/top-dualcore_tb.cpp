/*
 *  Dual-core tests: run with VFLAGS="-GN_CORES=2"
 */

#include "cpu_testbench.h"

#define CYCLES 20000

// two cores add to the same counter, no add may get lost
TEST_F(CpuTestbench, AmoCounterTest)
{
    setupTest("amo_counter");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 200u);
}