/*
 *  Forwarding tests: each program uses a register soon after it is written
 *  They also pass on the single-cycle CPU where there is nothing to forward
 */

#include "cpu_testbench.h"

#define CYCLES 10000

TEST_F(CpuTestbench, HazardLoadStoreTest)
{
    setupTest("hazard_load_store");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 25u);
}

TEST_F(CpuTestbench, HazardAluBneTest)
{
    setupTest("hazard_alu_bne");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 11u);
}

TEST_F(CpuTestbench, HazardLoadBneTest)
{
    setupTest("hazard_load_bne");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 13u);
}

TEST_F(CpuTestbench, HazardBranchShadowTest)
{
    setupTest("hazard_branch_shadow");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 5u);
}

TEST_F(CpuTestbench, HazardJalFlushTest)
{
    setupTest("hazard_jal_flush");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 11u);
}