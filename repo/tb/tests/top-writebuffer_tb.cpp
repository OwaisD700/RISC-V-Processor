/*
 *  Write buffer tests: each program loads soon after a store
 *  They also pass on the CPU without a write buffer
 */

#include "cpu_testbench.h"

#define CYCLES 10000

// a load that misses straight after a store to the same line must see the stored value
TEST_F(CpuTestbench, StoreThenLoadTest)
{
    setupTest("wbuf_store_load");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 42u);
}

// more stores in a row than the buffer holds, every value must still arrive
TEST_F(CpuTestbench, FullBufferTest)
{
    setupTest("wbuf_full");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 21u);
}

// a byte store after a word store to the same address lands on top of it
TEST_F(CpuTestbench, StoresInOrderTest)
{
    setupTest("wbuf_order");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 0x11111122u);
}