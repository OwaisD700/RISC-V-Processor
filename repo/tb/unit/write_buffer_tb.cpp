/*
 *  Write buffer tests for B: a store is taken straight away, stores leave in order,
 *  a full buffer stalls and Bypass skips the buffer
 */

#include "testbench.h"

unsigned int ticks = 0;

const int SW = 0b010;

class WriteBufferTestbench : public Testbench
{
protected:
    void initializeInputs() override
    {
        // setting every input to 0, memory never answers unless a test says so
        top->clk = 0;
        top->rst = 0;
        top->Bypass = 0;
        top->WriteReqIn = 0;
        top->WriteAddrIn = 0;
        top->WriteDataIn = 0;
        top->WriteFunct3In = 0;
        top->WriteDoneOut = 0;

        // empty the buffer
        top->rst = 1;
        runSimulation(1);
        top->rst = 0;
    }

    // hold a store until the buffer takes it and return how many cycles it waited (-1 if never)
    int store(uint32_t addr, uint32_t data, int maxCycles = 10)
    {
        top->WriteReqIn = 1;
        top->WriteAddrIn = addr;
        top->WriteDataIn = data;
        top->WriteFunct3In = SW;
        for (int i = 1; i <= maxCycles; i++)
        {
            runSimulation(1);
            if (top->WriteDoneIn)
            {
                top->WriteReqIn = 0;
                return i;
            }
        }
        return -1;
    }

    // main_mem finishes the store at the front of the buffer
    void memoryDone()
    {
        top->WriteDoneOut = 1;
        runSimulation(1);
        top->WriteDoneOut = 0;
    }
};

// the L1 gets WriteDone after one cycle even though main_mem hasn't answered
TEST_F(WriteBufferTestbench, StoreTakenStraightAway)
{
    EXPECT_EQ(top->WbufEmpty, 1);
    EXPECT_EQ(store(0x200, 42), 1);
    EXPECT_EQ(top->WbufEmpty, 0);
    EXPECT_EQ(top->WriteReqOut, 1);
    EXPECT_EQ(top->WriteAddrOut, 0x200u);
    EXPECT_EQ(top->WriteDataOut, 42u);
}

// stores go to main_mem in the order they came in
TEST_F(WriteBufferTestbench, StoresLeaveInOrder)
{
    store(0x300, 1);
    store(0x304, 2);
    store(0x308, 3);
    EXPECT_EQ(top->WriteAddrOut, 0x300u);
    memoryDone();
    EXPECT_EQ(top->WriteAddrOut, 0x304u);
    memoryDone();
    EXPECT_EQ(top->WriteAddrOut, 0x308u);
    memoryDone();
    EXPECT_EQ(top->WbufEmpty, 1);
    EXPECT_EQ(top->WriteReqOut, 0);
}

// 4 stores fill it and the 5th waits until main_mem frees a slot
TEST_F(WriteBufferTestbench, FullBufferStalls)
{
    for (int i = 0; i < 4; i++)
        EXPECT_NE(store(0x400 + 4 * i, i), -1) << "store " << i; // taken while there is room
    EXPECT_EQ(top->WbufFull, 1);

    EXPECT_EQ(store(0x410, 4, 5), -1); // held for 5 cycles, never taken
    EXPECT_EQ(top->WbufFull, 1);

    top->WriteReqIn = 1; // the 5th store is still waiting
    memoryDone();
    runSimulation(1);
    EXPECT_EQ(top->WriteDoneIn, 1); // a slot came free so it goes in
    EXPECT_EQ(top->WriteAddrOut, 0x404u); // 0x400 has left, 0x404 is next
}

// with Bypass high (binc, amoadd) the store goes straight through and waits for main_mem
TEST_F(WriteBufferTestbench, BypassSkipsBuffer)
{
    top->Bypass = 1;
    top->WriteReqIn = 1;
    top->WriteAddrIn = 0x80;
    top->WriteDataIn = 7;
    top->eval();
    EXPECT_EQ(top->WriteReqOut, 1);
    EXPECT_EQ(top->WriteAddrOut, 0x80u);
    EXPECT_EQ(top->WriteDoneIn, 0);
    top->WriteDoneOut = 1;
    top->eval();
    EXPECT_EQ(top->WriteDoneIn, 1);
    EXPECT_EQ(top->WbufEmpty, 1);
}