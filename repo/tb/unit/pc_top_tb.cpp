// Check the program counter's reset, clock timing
#include "base_testbench.h"

#include <cstdint>

class PcTestbench : public BaseTestbench
{
protected:
    // Begin with a low clock and the normal next-instruction path selected
    const std::uint32_t RESET = 0xBFC00000u;
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 0;
        top->en = 1;
        top->Mispredict = 0;
        top->RedirectPC = 0;
        top->PredTaken = 0;
        top->PredTarget = 0;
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
};

// Reset must clear the PC immediately without waiting for a clock edge
TEST_F(PcTestbench, AsynchronousResetBetweenClockEdges)
{
    clockCycle();
    clockCycle();
    ASSERT_EQ(top->PC, RESET + 8u);

    // Reset while the clock remains low
    top->rst = 1;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 0u);
    top->rst = 0;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 0u);

    top->clk = 1;
    top->eval();
    ASSERT_EQ(top->PC, RESET + 4u);

    // Reset while the clock remains high
    top->rst = 1;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 0u);
    top->rst = 0;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 0u);
}

// While reset is asserted, neither a redirect nor a predicted target may move the PC
TEST_F(PcTestbench, ResetHasPriorityOverBothPcPaths)
{
    clockCycle();
    ASSERT_EQ(top->PC, RESET + 4u);

    // redirect path while in reset
    top->Mispredict = 1;
    top->RedirectPC = RESET + 24u;
    top->rst = 1;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 0u);
    clockCycle();
    EXPECT_EQ(top->PC, RESET + 0u);

    // predicted path while in reset
    top->Mispredict = 0;
    top->PredTaken = 1;
    top->PredTarget = RESET + 0x100u;
    clockCycle();
    EXPECT_EQ(top->PC, RESET + 0u);

    // release reset with no redirect or prediction: normal step
    top->PredTaken = 0;
    top->rst = 0;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 0u);
    clockCycle();
    EXPECT_EQ(top->PC, RESET + 4u);
}

// With both selects low, PC steps by 4 whatever is on the redirect and predicted-target inputs
TEST_F(PcTestbench, SequentialPathIgnoresRedirectAndPredictionData)
{
    const std::uint32_t junk[] = {0u, 12u, 0xfffffffcu, 0x12345678u};

    top->Mispredict = 0;
    top->PredTaken = 0;

    // junk on RedirectPC
    for (unsigned int i = 0; i < 4; ++i)
    {
        SCOPED_TRACE(i);
        top->RedirectPC = junk[i];
        clockCycle();
        EXPECT_EQ(top->PC, RESET + 4u*(i+1));
    }

    // junk on PredTarget
    top->RedirectPC = 0;
    for (unsigned int i = 0; i < 4; ++i)
    {
        SCOPED_TRACE(i);
        top->PredTarget = junk[i];
        clockCycle();
        EXPECT_EQ(top->PC, RESET + 16u + 4u*(i+1));
    }
}

// Mispredict loads RedirectPC as an absolute address on the next rising edge
TEST_F(PcTestbench, Redirect)
{
    top->Mispredict = 1;
    top->RedirectPC = 0x12345678u; 
    top->eval();
    EXPECT_EQ(top->PC, RESET);
    clockCycle();
    EXPECT_EQ(top->PC, 0x12345678u);

    
    top->RedirectPC = 0x11111111u;
    clockCycle();
    EXPECT_EQ(top->PC, 0x11111111u);


    top->RedirectPC = RESET + 16u;
    clockCycle();
    EXPECT_EQ(top->PC, RESET + 16u);

    // target equal to current PC
    top->RedirectPC = RESET + 16u;
    clockCycle();
    EXPECT_EQ(top->PC, RESET + 16u);

    // PC continues incrementing by 4u when Mispredict is low
    top->Mispredict = 0;
    clockCycle();
    EXPECT_EQ(top->PC, RESET + 20u);
}

// Changing redirect or prediction inputs, or lowering the clock, must not update the stored PC
TEST_F(PcTestbench, HoldsWithoutRisingEdgeIncludingFallingEdge)
{
    clockCycle();
    ASSERT_EQ(top->PC, RESET + 4u);

    top->Mispredict = 1;
    top->RedirectPC = RESET + 100u;
    top->PredTaken = 1;
    top->PredTarget = RESET + 50u;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 4u);
    top->eval();
    EXPECT_EQ(top->PC, RESET + 4u);

    top->clk = 1;
    top->eval();
    ASSERT_EQ(top->PC, RESET + 100u);

    top->RedirectPC = 0xfffffffcu;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 100u);
    top->Mispredict = 0;
    top->PredTaken = 0;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 100u);

    top->clk = 0;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 100u);
    top->clk = 1;
    top->eval();
    EXPECT_EQ(top->PC, RESET + 104u);
}

// PC + 4 wraps around to 0 at the top of the 32-bit address range
TEST_F(PcTestbench, PcPlus4WrapsAtThirtyTwoBits)
{
    // redirect to the last word address
    top->Mispredict = 1;
    top->RedirectPC = 0xfffffffcu;  
    clockCycle();
    EXPECT_EQ(top->PC, 0xfffffffcu);
    EXPECT_EQ(top->PCPlus4, 0x00000000u);

    top->Mispredict = 0;
    clockCycle();
    EXPECT_EQ(top->PC, 0x00000000u);
    EXPECT_EQ(top->PCPlus4, 0x00000004u);
}

// PCPlus4 is combinational: it always equals PC + 4, with no clock edge needed
TEST_F(PcTestbench, PcPlus4UpdatesWithoutClock)
{
    top->eval();
    EXPECT_EQ(top->PC, RESET);
    EXPECT_EQ(top->PCPlus4, RESET + 4u);

    // changing inputs with no clock edge leaves PC and PCPlus4 alone
    top->Mispredict = 1;
    top->RedirectPC = 0x100u;
    top->eval();
    EXPECT_EQ(top->PC, RESET);
    EXPECT_EQ(top->PCPlus4, RESET + 4u);

    // after a clock edge, PCPlus4 follows the new PC
    clockCycle();
    EXPECT_EQ(top->PC, 0x100u);
    EXPECT_EQ(top->PCPlus4, 0x104u);
}

// If PredTaken is high PC goes to PredTarget on the next rising edge
TEST_F(PcTestbench, PredictedPath)
{
    top->PredTaken = 1; 
    top->PredTarget = 0x12345678u;
    top->eval();
    EXPECT_EQ(top->PC, RESET);   // nothing happens without a clock edge
    clockCycle();
    EXPECT_EQ(top->PC, 0x12345678u);

    top->PredTaken = 0;
    clockCycle();
    EXPECT_EQ(top->PC, 0x12345678u + 4u);
}

// If PredTaken and Mispredict are both high PC goes to RedirectPC on the next rising edge
TEST_F(PcTestbench, MispredictPriority)
{
    top->Mispredict = 1;
    top->RedirectPC = 0x000ABCDEu;
    top->PredTaken = 1; 
    top->PredTarget = 0x12345678u;
    top->eval();
    EXPECT_EQ(top->PC, RESET);   // nothing happens without a clock edge
    clockCycle();
    EXPECT_EQ(top->PC, 0x000ABCDEu);

    top->PredTaken = 0;
    top->Mispredict = 0;
    clockCycle();
    EXPECT_EQ(top->PC, 0x000ABCDEu + 4u);
}


// If en is low the PC holds, even with a predicted target, and resumes stepping when en goes high
TEST_F(PcTestbench, Hold)
{
    clockCycle();
    clockCycle();
    ASSERT_EQ(top->PC, RESET + 8u);

    top->en = 0;
    top->PredTaken = 1;
    top->PredTarget = 0x12345678u;
    for(unsigned int i = 0; i < 10; i++){
        SCOPED_TRACE(i);
        clockCycle();
        EXPECT_EQ(top->PC, RESET + 8u);
    }

    top->PredTaken = 0;
    top->en = 1;
    clockCycle();
    EXPECT_EQ(top->PC, RESET + 12u);
}

// If en is low the PC holds even when Mispredict is high, and resumes stepping once en goes high
TEST_F(PcTestbench, StallBeatsRedirect)
{
    clockCycle();
    clockCycle();
    ASSERT_EQ(top->PC, RESET + 8u);

    top->en = 0;
    top->Mispredict = 1;
    top->RedirectPC = 0x12345678u;
    for(unsigned int i = 0; i < 10; i++){
        SCOPED_TRACE(i);
        clockCycle();
        EXPECT_EQ(top->PC, RESET + 8u);
    }

    top->Mispredict = 0;
    top->en = 1;
    clockCycle();
    EXPECT_EQ(top->PC, RESET + 12u);
}



// Pass command-line options to the simulator and run the GoogleTest cases
int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
