#include "testbench.h"

unsigned int ticks = 0;

class RmwTest : public Testbench
{
protected:
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 1;
        top->BincM = 0;
        top->AmoM = 0;
        top->WbufEmpty = 1;
        top->ExecResultM = 0x101;
        top->WriteDataM = 0;
        top->CacheBusyM = 0;
        top->CacheReadDataM = 0;
        tick();
        top->rst = 0;
        top->eval();
    }

    void tick()
    {
        top->clk = 0;
        top->eval();
        top->clk = 1;
        top->eval();
        top->clk = 0;
        top->eval();
    }
};

TEST_F(RmwTest, ByteIncrementWaitsForReadAndWrite)
{
    top->BincM = 1;
    top->CacheBusyM = 1;
    tick();
    EXPECT_TRUE(top->RmwReadM);
    EXPECT_FALSE(top->RmwWriteM);
    EXPECT_TRUE(top->RmwBusyM);
    EXPECT_FALSE(top->Lock);
    EXPECT_EQ(top->RmwFunct3M, 4);  // lbu
    top->CacheReadDataM = 0xfe;
    top->CacheBusyM = 0;
    top->eval();
    EXPECT_TRUE(top->RmwBusyM);
    tick();
    top->CacheReadDataM = 0x84;
    top->CacheBusyM = 1;
    tick();
    EXPECT_FALSE(top->RmwReadM);
    EXPECT_TRUE(top->RmwWriteM);
    EXPECT_TRUE(top->RmwBusyM);
    EXPECT_EQ(top->RmwFunct3M, 0);  // sb
    EXPECT_EQ(top->RmwWriteDataM, 0xffu);
    EXPECT_EQ(top->RmwResultM, 0xffu);
    top->CacheBusyM = 0;
    top->eval();
    EXPECT_FALSE(top->RmwBusyM);
    EXPECT_TRUE(top->RmwWriteM);
    tick();
    // The next instruction can be an identical binc and need no idle cycle.
    top->CacheReadDataM = 0xff;
    tick();
    EXPECT_EQ(top->RmwResultM, 0u);
    EXPECT_EQ(top->RmwWriteDataM, 0u);
}

TEST_F(RmwTest, WordModeDrainsThenHoldsTheLockUntilTheWriteCompletes)
{
    top->AmoM = 1;
    top->WbufEmpty = 0;
    tick();
    EXPECT_TRUE(top->RmwBusyM);
    EXPECT_FALSE(top->Lock);
    EXPECT_FALSE(top->RmwReadM);
    top->WbufEmpty = 1;
    top->CacheBusyM = 1;
    tick();
    EXPECT_TRUE(top->Lock);
    EXPECT_TRUE(top->RmwReadM);
    EXPECT_EQ(top->RmwFunct3M, 2);  // lw/sw
    top->WriteDataM = 3;
    top->CacheReadDataM = 0xffffffffu;
    top->CacheBusyM = 0;
    tick();
    top->CacheBusyM = 1;
    top->WbufEmpty = 0;
    tick();
    EXPECT_TRUE(top->Lock);
    EXPECT_TRUE(top->RmwWriteM);
    EXPECT_EQ(top->RmwWriteDataM, 2u);
    EXPECT_EQ(top->RmwResultM, 0xffffffffu);
    top->CacheBusyM = 0;
    top->eval();
    EXPECT_FALSE(top->RmwBusyM);
    EXPECT_TRUE(top->Lock);
    tick();
    top->AmoM = 0;
    top->eval();
    EXPECT_FALSE(top->Lock);
    EXPECT_FALSE(top->RmwReadM);
    EXPECT_FALSE(top->RmwWriteM);
}
