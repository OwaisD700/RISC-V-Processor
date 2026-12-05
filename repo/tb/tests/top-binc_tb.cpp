#include "cpu_testbench.h"
#include <cstdlib>

// Set BINC_EN to the same value as top's Verilator parameter override.
TEST_F(CpuTestbench, BincByteLanesAndWriteback)
{
    const char *enabled = std::getenv("BINC_EN");
    const bool useBinc = enabled && std::string(enabled) == "1";
    setupTest("binc_lanes");
    initSimulation();
    runSimulation(1000);
    EXPECT_EQ(top_->a0, useBinc ? 1u : 2u);
}
