#include "cpu_testbench.h"

TEST_F(CpuTestbench, ForwardedRs1SurvivesColdLoad)
{
    setupTest("held_cold_load");
    initSimulation();
    runSimulation(100);
    EXPECT_EQ(top_->a0, 43u);
}

TEST_F(CpuTestbench, ForwardedRs2SurvivesColdStore)
{
    setupTest("held_cold_store");
    initSimulation();
    runSimulation(100);
    EXPECT_EQ(top_->a0, 43u);
}
