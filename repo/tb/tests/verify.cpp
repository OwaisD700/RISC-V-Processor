#include <cstdlib>
#include <utility>

#include "cpu_testbench.h"

#define CYCLES 10000

TEST_F(CpuTestbench, TestAddiBne)
{
    setupTest("1_addi_bne");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 254);
}

TEST_F(CpuTestbench, TestLiAdd)
{
    setupTest("2_li_add");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 1000);
}

TEST_F(CpuTestbench, TestLbuSb)
{
    setupTest("3_lbu_sb");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 300);
}

TEST_F(CpuTestbench, TestJalRet)
{
    setupTest("4_jal_ret");
    initSimulation();
    runSimulation(CYCLES);
    EXPECT_EQ(top_->a0, 53);
}

TEST_F(CpuTestbench, TestPdf)
{
    setupTest("5_pdf");
    setData("reference/gaussian.mem");
    initSimulation();
    runSimulation(CYCLES * 100);
    EXPECT_EQ(top_->a0, 15363);
}

TEST_F(CpuTestbench, TestF1)
{
    setupTest("f1");
    initSimulation();

    // lights turn on one at a time, all go off, then starts again
    uint32_t expected[] = {0b00000000, 0b00000001, 0b00000011, 0b00000111, 0b00001111,
        0b00011111, 0b00111111, 0b01111111, 0b11111111, 0b00000000, 0b00000001, 0b00000011};
    int next = 0;
    uint32_t last = top_->a0;
    int held = 0;

    for (int i = 0; i < CYCLES && next < 12; i++)
    {
        runSimulation(1);
        if (top_->a0 == last)
            held++;
        else
        {
            // a value held for one cycle is between the add and addi, not a light state
            if (held > 1)
            {
                EXPECT_EQ(last, expected[next]);
                next++;
            }
            last = top_->a0;
            held = 0;
        }
    }
    EXPECT_EQ(next, 12); // every state was seen
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    auto res = RUN_ALL_TESTS();
    return res;
}
