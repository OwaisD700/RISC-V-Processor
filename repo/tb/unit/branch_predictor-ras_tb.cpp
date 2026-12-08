#include "testbench.h"
#include <cstdlib>

unsigned int ticks = 0;

static bool rasOn()
{
    const char *e = std::getenv("RAS_EN");
    return (e && std::atoi(e) != 0);
}

// instruction encodings
static const unsigned NOP      = 0x00000013u;  // addi x0, x0, 0
static const unsigned CALL     = 0x000000EFu;  // jal  x1, 0
static const unsigned JALRCALL = 0x000280E7u;  // jalr x1, 0(x5)
static const unsigned RET      = 0x00008067u;  // jalr x0, 0(x1)
static const unsigned IJUMP    = 0x00028067u;  // jalr x0, 0(x5): not a ret
static const unsigned JUMP     = 0x0000006Fu;  // jal  x0, 0: not a call

class RasTest : public Testbench
{
protected:
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 1;
        top->PCF = 0;
        top->InstrF = NOP;
        top->StallF = 0;
        top->UpdateBranch = 0;
        top->UpdateEn = 0;
        top->UpdatePC = 0;
        top->UpdateTaken = 0;
        top->UpdateTarget = 0;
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

    // fetch one instruction for one cycle
    void fetch(unsigned pc, unsigned instr)
    {
        top->PCF = pc;
        top->InstrF = instr;
        top->eval();
        tick();
    }

    // fetch a ret: it must be predicted taken, to 'target'
    void expectRet(unsigned pc, unsigned target)
    {
        top->PCF = pc;
        top->InstrF = RET;
        top->eval();
        EXPECT_TRUE(top->PredTakenF);
        EXPECT_EQ(top->PredTargetF, target) << "ret at " << std::hex << pc;
        tick();
    }
};

// a call pushes pc+4, the ret predicts it
TEST_F(RasTest, CallThenRetPredictsReturnAddress)
{
    if(!rasOn()){
        GTEST_SKIP();
    }
    fetch(0x100, CALL);
    expectRet(0x200, 0x104);
}

// nested calls come back in the reverse order
TEST_F(RasTest, NestedCallsReturnInOrder)
{
    if(!rasOn()){
        GTEST_SKIP();
    }
    fetch(0x100, CALL);
    fetch(0x200, CALL);
    fetch(0x300, CALL);
    expectRet(0x400, 0x304);
    expectRet(0x404, 0x204);
    expectRet(0x408, 0x104);
}

// jalr with rd = x1 is also a call
TEST_F(RasTest, JalrCallPushes)
{
    if (!rasOn()){
        GTEST_SKIP();
    }
    fetch(0x100, JALRCALL);
    expectRet(0x200, 0x104);
}

// a jalr that is not a ret does not pop, and a plain jump does not push
TEST_F(RasTest, OnlyCallsPushAndOnlyRetsPop)
{
    if (!rasOn()){
        GTEST_SKIP();
    }
    fetch(0x100, CALL);                      // push 0x104
    fetch(0x200, JUMP);                      // jal x0: must not push
    top->PCF = 0x300;
    top->InstrF = IJUMP;                     // jalr x0, 0(x5): not a ret
    top->eval();
    EXPECT_FALSE(top->PredTakenF);           // not predicted (no BTB entry)
    tick();                                  // and it must not pop
    expectRet(0x400, 0x104);
}

// a stalled fetch pushes once, not once per stalled cycle
TEST_F(RasTest, StalledCallPushesOnce)
{
    if (!rasOn()){
        GTEST_SKIP();
    }
    fetch(0x100, CALL);                      // A: push 0x104
    top->PCF = 0x200;
    top->InstrF = CALL;                      // B, held in fetch
    top->StallF = 1;
    top->eval();
    tick();
    tick();
    tick();                                  // three stalled cycles: no push
    top->StallF = 0;
    tick();                                  // B is pushed once
    expectRet(0x300, 0x204);
    expectRet(0x304, 0x104);
}

// the stack holds 4 entries; a fifth call overwrites the oldest
TEST_F(RasTest, OverflowOverwritesOldest)
{
    if (!rasOn()){
        GTEST_SKIP();
    }
    fetch(0x100, CALL);
    fetch(0x200, CALL);
    fetch(0x300, CALL);
    fetch(0x400, CALL);
    fetch(0x500, CALL);                      // overwrites the 0x104 entry
    expectRet(0x600, 0x504);
    expectRet(0x604, 0x404);
    expectRet(0x608, 0x304);
    expectRet(0x60C, 0x204);
}

// RAS_EN = 0: a ret is not predicted from the stack
TEST_F(RasTest, RetNotPredictedWhenOff)
{
    if (rasOn()){
        GTEST_SKIP();
    }
    fetch(0x100, CALL);
    top->PCF = 0x200;
    top->InstrF = RET;
    top->eval();
    EXPECT_FALSE(top->PredTakenF);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}