/*
 *  Forwarding tests: each program uses a register soon after it is written
 *  They also pass on the single-cycle CPU where there is nothing to forward
 */

#include "cpu_testbench.h"

#define CYCLES 10000

// next instruction uses the result (EX/MEM to EX)
TEST_F(CpuTestbench, ForwardFromMemTest)
{
    setupTest("fwd_ex");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 6u);
}

// result used two instructions later (MEM/WB to EX)
TEST_F(CpuTestbench, ForwardFromWbTest)
{
    setupTest("fwd_mem");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 10u);
}

// same register written twice in a row, the newer value wins
TEST_F(CpuTestbench, ForwardNewestTest)
{
    setupTest("fwd_newest");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 4u);
}

// a write to x0 is never forwarded
TEST_F(CpuTestbench, NoForwardX0Test)
{
    setupTest("fwd_x0");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 7u);
}

// result used three instructions later (regfile write-through)
TEST_F(CpuTestbench, RegfileWriteThroughTest)
{
    setupTest("fwd_regfile");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 18u);
}

// load then use straight away (stall then forward)
TEST_F(CpuTestbench, LoadUseTest)
{
    setupTest("load_use");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 42u);
}