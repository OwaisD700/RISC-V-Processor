// Check the branch predictor's lookup, training, hysterisis and aliasing
#include "base_testbench.h"

#include <cstdint>

class PredictorTestbench : public BaseTestbench
{
protected:
    const std::uint32_t BASE = 0xBFC00000u;

    // Two addresses with the same index bits [5:2] but different tag bits [31:6]
    const std::uint32_t A1 = 0xBFC00008u;
    const std::uint32_t A2 = 0xBFC00048u;

    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 0;
        top->PCF = BASE;
        top->UpdateEn = 0;
        top->UpdatePC = BASE;
        top->UpdateTaken = 0;
        top->UpdateTarget = BASE;
    }

    void SetUp() override
    {
        BaseTestbench::SetUp();
        top->eval();
        top->rst = 1;
        top->eval();
        top->rst = 0;
        top->eval();
    }

    // Evaluate low, high and low so the DUT sees one rising edge and one falling edge
    void clockCycle()
    {
        top->clk = 0;
        top->eval();
        top->clk = 1;
        top->eval();
        top->clk = 0;
        top->eval();
    }

    // Send one update for a branch at pc, then stop updating
    void train(std::uint32_t pc, bool taken, std::uint32_t target){
        top->UpdateEn = 1;
        top->UpdatePC = pc;
        top->UpdateTaken = taken;
        top->UpdateTarget = target;
        clockCycle();
        top->UpdateEn = 0;
    }

    // Look up a fetch address (combinational)
    void lookup(std::uint32_t pc){
        top->PCF = pc;
        top->eval();
    }
};

// Nothing is predicted before any training
TEST_F(PredictorTestbench, NoPredictionAfterReset)
{
    for(std::uint32_t off = 0; off < 0x100; off +=4){
        lookup(BASE + off);
        EXPECT_EQ(top->PredTakenF, 0);
    }
}

// One taken update allocates an entry that predicts taken with the correct target
TEST_F(PredictorTestbench, OneTakenUpdateAllocatesAndPredicts)
{
    train(A1, true, BASE + 0x40u);
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
    EXPECT_EQ(top->PredTargetF, BASE + 0x40u);
}

// Training only takes effect on the rising edge, not when the inputs change
TEST_F(PredictorTestbench, LearnsOnlyOnRisingEdge)
{
    top->UpdateEn = 1;
    top->UpdatePC = A1;
    top->UpdateTaken = 1;
    top->UpdateTarget = BASE + 0x40u;
    top->eval();                          // no clock edge yet
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);

    clockCycle();                         // the edge: now it learns
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
}

// The lookup is combinational: changing PCF changes the answer with no clock
TEST_F(PredictorTestbench, LookupIsCombinational)
{
    train(A1, true, BASE + 0x40u);
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
    lookup(A1 + 4u);                       // a different index, no entry
    EXPECT_EQ(top->PredTakenF, 0);
    lookup(A1);                            // and back again
    EXPECT_EQ(top->PredTakenF, 1);
}

// From weakly taken, one not-taken update stops the prediction
TEST_F(PredictorTestbench, FreshEntryFlipsAfterOneNotTaken)
{
    train(A1, true, BASE + 0x40u);         // allocated as weakly taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
    train(A1, false, BASE + 0x40u);        // weakly not taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);
}

// From strongly taken, one not-taken update does not change the prediction, two do
TEST_F(PredictorTestbench, StronglyTakenNeedsTwoNotTakenToFlip)
{
    train(A1, true, BASE + 0x40u);         // weakly taken
    train(A1, true, BASE + 0x40u);         // strongly taken
    train(A1, true, BASE + 0x40u);         // stays strongly taken (saturates)
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);

    train(A1, false, BASE + 0x40u);        // weakly taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);

    train(A1, false, BASE + 0x40u);        // weakly not taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);
}

// A not-taken branch can recover: one taken update from weakly not taken predicts taken again
TEST_F(PredictorTestbench, RecoversFromWeaklyNotTaken)
{
    train(A1, true, BASE + 0x40u);
    train(A1, false, BASE + 0x40u);        // weakly not taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);
    train(A1, true, BASE + 0x40u);         // weakly taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
}

// The counter saturates at strongly not taken: it takes two taken updates to predict taken
TEST_F(PredictorTestbench, SaturatesAtStronglyNotTaken)
{
    train(A1, true, BASE + 0x40u);
    train(A1, false, BASE + 0x40u);        // weakly not taken
    train(A1, false, BASE + 0x40u);        // strongly not taken
    train(A1, false, BASE + 0x40u);        // stays strongly not taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);

    train(A1, true, BASE + 0x40u);         // weakly not taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);
    train(A1, true, BASE + 0x40u);         // weakly taken
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
}

// With UpdateEn low, nothing is learned
TEST_F(PredictorTestbench, UpdatesIgnoredWhenDisabled)
{
    top->UpdateEn = 0;
    top->UpdatePC = A1;
    top->UpdateTaken = 1;
    top->UpdateTarget = BASE + 0x40u;
    for (int i = 0; i < 5; ++i){
        clockCycle();
    }
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);
}

// With UpdateEn low, an existing entry's counter does not move either
TEST_F(PredictorTestbench, DisabledUpdatesDoNotMoveCounter)
{
    train(A1, true, BASE + 0x40u);         // weakly taken
    top->UpdateEn = 0;
    top->UpdatePC = A1;
    top->UpdateTaken = 0;
    for (int i = 0; i < 5; ++i){
        clockCycle();                     // not-taken updates, but disabled
    }
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
}


// A different branch sharing the same slot is not predicted from the first branch's entry
TEST_F(PredictorTestbench, AliasWithDifferentTagIsNotPredicted)
{
    train(A1, true, BASE + 0x40u);
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
    lookup(A2);
    EXPECT_EQ(top->PredTakenF, 0);
}

// A taken update from the aliasing branch replaces the first branch's entry
TEST_F(PredictorTestbench, AliasingTakenUpdateEvictsOldEntry)
{
    train(A1, true, BASE + 0x40u);
    train(A1, true, BASE + 0x40u);         // strongly taken: still evicted
    train(A2, true, BASE + 0x80u);

    lookup(A2);
    EXPECT_EQ(top->PredTakenF, 1);
    EXPECT_EQ(top->PredTargetF, BASE + 0x80u);
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);
}

// A not-taken update from the aliasing branch does not evict the existing entry
TEST_F(PredictorTestbench, AliasingNotTakenUpdateKeepsOldEntry)
{
    train(A1, true, BASE + 0x40u);
    train(A2, false, BASE + 0x80u);
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
    lookup(A2);
    EXPECT_EQ(top->PredTakenF, 0);
}

// Branches in different slots do not affect each other
TEST_F(PredictorTestbench, DifferentIndexesAreIndependent)
{
    train(BASE + 0x04u, true, BASE + 0x100u);
    train(BASE + 0x08u, true, BASE + 0x200u);

    lookup(BASE + 0x04u);
    EXPECT_EQ(top->PredTakenF, 1);
    EXPECT_EQ(top->PredTargetF, BASE + 0x100u);
    lookup(BASE + 0x08u);
    EXPECT_EQ(top->PredTakenF, 1);
    EXPECT_EQ(top->PredTargetF, BASE + 0x200u);

    // changing one leaves the other alone
    train(BASE + 0x04u, false, BASE + 0x100u);
    lookup(BASE + 0x04u);
    EXPECT_EQ(top->PredTakenF, 0);
    lookup(BASE + 0x08u);
    EXPECT_EQ(top->PredTakenF, 1);
}

// The first and last of the 16 slots work like the others
TEST_F(PredictorTestbench, FirstAndLastEntries)
{
    const std::uint32_t first = BASE + 0x00u;   // index 0
    const std::uint32_t last = BASE + 0x3Cu;    // index 15

    train(first, true, BASE + 0x100u);
    train(last, true, BASE + 0x200u);

    lookup(first);
    EXPECT_EQ(top->PredTakenF, 1);
    EXPECT_EQ(top->PredTargetF, BASE + 0x100u);
    lookup(last);
    EXPECT_EQ(top->PredTakenF, 1);
    EXPECT_EQ(top->PredTargetF, BASE + 0x200u);

    // the slots wrap: BASE+0x40 shares index 0 with BASE but has a different tag
    lookup(BASE + 0x40u);
    EXPECT_EQ(top->PredTakenF, 0);
}

// Every one of the 16 slots can hold its own branch
TEST_F(PredictorTestbench, AllSlotsUsable)
{
    for (std::uint32_t i = 0; i < 16; ++i)
    {
        train(BASE + 4u * i, true, BASE + 0x1000u + 4u * i);
    }
    for (std::uint32_t i = 0; i < 16; ++i)
    {
        lookup(BASE + 4u * i);
        EXPECT_EQ(top->PredTakenF, 1) << "slot " << i;
        EXPECT_EQ(top->PredTargetF, BASE + 0x1000u + 4u * i) << "slot " << i;
    }
}

// Reset forgets everything, immediately and without a clock edge
TEST_F(PredictorTestbench, ResetClearsLearnedState)
{
    train(A1, true, BASE + 0x40u);
    train(BASE + 0x04u, true, BASE + 0x100u);
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);

    top->rst = 1;
    top->eval();                          // asynchronous: no clock needed
    top->rst = 0;
    top->eval();

    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);
    lookup(BASE + 0x04u);
    EXPECT_EQ(top->PredTakenF, 0);
}

// After a reset the predictor learns again from scratch
TEST_F(PredictorTestbench, RelearnsAfterReset)
{
    train(A1, true, BASE + 0x40u);
    train(A1, true, BASE + 0x40u);         // strongly taken
    top->rst = 1;
    top->eval();
    top->rst = 0;
    top->eval();

    train(A1, true, BASE + 0x40u);         // fresh entry: weakly taken, not strongly
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
    train(A1, false, BASE + 0x40u);        // one not-taken is enough to flip it
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 0);
}

// Documents the current design: a hit only moves the counter, so the stored target is kept
TEST_F(PredictorTestbench, TargetIsNotRefreshedOnHit)
{
    train(A1, true, BASE + 0x40u);
    train(A1, true, BASE + 0x80u);         // same branch, different target
    lookup(A1);
    EXPECT_EQ(top->PredTakenF, 1);
    EXPECT_EQ(top->PredTargetF, BASE + 0x40u);
}

// Pass command-line options to the simulator and run the GoogleTest cases
int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}