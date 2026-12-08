#include "testbench.h"
#include <cstdlib>

unsigned int ticks = 0;

static bool gshareOn()
{
    const char *e = std::getenv("GSHARE_EN");
    return (e && std::atoi(e) != 0);
}

static const unsigned NOP = 0x00000013u;

// A and X both map to BTB row 0 but have different tags, so X never hits
// once A is allocated: a not-taken update of X changes only the history
static const unsigned A = 0x100;
static const unsigned X = 0x1000;

class GshareTest : public Testbench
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

    // one resolved branch/jump reported to the predictor
    void update(unsigned pc, bool taken, unsigned target, bool isBranch)
    {
        top->UpdateEn = 1;
        top->UpdatePC = pc;
        top->UpdateTaken = taken;
        top->UpdateTarget = target;
        top->UpdateBranch = isBranch;
        top->eval();
        tick();
        top->UpdateEn = 0;
        top->UpdateBranch = 0;
        top->eval();
    }

    bool predict(unsigned pc)
    {
        top->PCF = pc;
        top->InstrF = NOP;
        top->eval();
        return top->PredTakenF;
    }

    // not-taken update of a PC that is not in the BTB: shifts a 0 into
    // the history and changes nothing else
    void shiftZero()
    {
        update(X, false, 0, true);
    }
};

// Same PC, different history, different prediction.
TEST_F(GshareTest, HistorySelectsCounter)
{
    if(!gshareOn()){
        GTEST_SKIP();
    }
    update(A, true, 0x200, true);       // allocate A, history 0001
    shiftZero();
    shiftZero();
    shiftZero();
    shiftZero();            // history back to 0000
    update(A, false, 0x200, true);      // history 0000: counter 0 -> WNT
    update(A, false, 0x200, true);      // counter 0 -> SNT, history stays 0000
    EXPECT_FALSE(predict(A));       // history 0000 -> counter 0 -> not taken

    update(A, true, 0x200, true);       // counter 0 -> WNT, history becomes 0001
    EXPECT_TRUE(predict(A));          // history 0001 -> counter 1 (untouched, WT)
    EXPECT_EQ(top->PredTargetF, 0x200u);   // BTB target does not depend on history
}

// gshare off: history is ignored, the one counter for A decides
TEST_F(GshareTest, GshareOffIgnoresHistory)
{
    if(gshareOn()){
        GTEST_SKIP();
    }
    update(A, true, 0x200, true);
    shiftZero();
    shiftZero();
    shiftZero();
    shiftZero();
    update(A, false, 0x200, true);
    update(A, false, 0x200, true);      // counter 0 -> SNT
    EXPECT_FALSE(predict(A));
    update(A, true, 0x200, true);       // counter 0 -> WNT: still not taken
    EXPECT_FALSE(predict(A));
}

// a non-branch update (UpdateBranch = 0, e.g. jal) must not shift the history
TEST_F(GshareTest, NonBranchUpdateDoesNotShiftHistory)
{
    if(!gshareOn()){
        GTEST_SKIP();
    }
    update(A, true, 0x200, true);       // allocate A, history 0001
    update(A, false, 0x200, false);     // counter 1 -> WNT, history must stay 0001
    update(A, false, 0x200, false);     // counter 1 -> SNT
    EXPECT_FALSE(predict(A));        // history 0001 -> counter 1 -> not taken
}

// a not-taken update of an unknown branch does not allocate a BTB entry
TEST_F(GshareTest, NotTakenUpdateDoesNotAllocate)
{
    update(A, false, 0x200, true);
    EXPECT_FALSE(predict(A));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}