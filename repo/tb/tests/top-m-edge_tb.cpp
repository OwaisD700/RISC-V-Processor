#include "cpu_testbench.h"

// M must be switched on:
// VFLAGS="-GM_EN=1 -CFLAGS -DTEST_RV32M_ENABLED=1" ./doit.sh tests/top-m-edge_tb.cpp
TEST_F(CpuTestbench, MEdgeCases)
{
    setupTest("m_edge");
    initSimulation();
    runSimulation(500);
#if defined(TEST_RV32M_ENABLED) && TEST_RV32M_ENABLED
    EXPECT_EQ(top_->a0, 2u);   // M on: every edge case matches the spec
#else
    EXPECT_EQ(top_->a0, 1u);   // M off: the first div leaves t2 unchanged, so it fails
#endif
}