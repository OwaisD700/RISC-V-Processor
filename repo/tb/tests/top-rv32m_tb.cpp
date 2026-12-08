#include "cpu_testbench.h"

// The default doit.sh run checks switch-off behavior. For an enabled build,
// use -GM_EN=1 and pass -DTEST_RV32M_ENABLED=1 in the Verilator CFLAGS.
TEST_F(CpuTestbench, Rv32mPipeline)
{
#if defined(TEST_RV32M_ENABLED) && TEST_RV32M_ENABLED
    setupTest("rv32m_pipeline");
#else
    setupTest("rv32m_disabled");
#endif
    initSimulation();
    runSimulation(600);
    EXPECT_EQ(top_->a0, 43u);
}
