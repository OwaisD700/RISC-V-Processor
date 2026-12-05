/*
 *  Verifies the L2 cache against the cases in l2_cache_cases.md
 */

#include "testbench.h"

unsigned int ticks = 0;

const int SB = 0b000, SW = 0b010;

class L2CacheTestbench : public Testbench
{
protected:
    // pretend main_mem
    uint32_t mem[0x20000] = {}; // every data address, all 0 to start
    int latency = 6;
    int wait = -1; // -1 when no request is being handled
    int busy = 0; // cycles the last read or write waited
    int mainReads = 0; // reads that reached main_mem
    int hits = 0; // cycles with L2Hit high

    void initializeInputs() override
    {
        // every input to 0
        top->clk = 0;
        top->rst = 0;
        top->ReadReq = 0;
        top->ReadAddr = 0;
        top->WriteReq = 0;
        top->WriteAddr = 0;
        top->WriteData = 0;
        top->WriteFunct3 = 0;
        top->MainReadDone = 0;
        top->MainWriteDone = 0;

        for (int i = 0; i < 4; i++)
            top->MainReadLine[i] = 0;

        // memory from the case table
        mem[0x10000] = 0x12345678;
        mem[0x12000] = 0xCAFEF00D;
        mem[0x14000] = 0x0BADF00D;

        // empty the cache
        top->rst = 1;
        runSimulation(1);
        top->rst = 0;
    }

    // pretend main_mem answers: MainReadDone with the line or MainWriteDone, LATENCY cycles after a request
    void respond()
    {
        top->eval();
        if (top->MainReadReq || top->MainWriteReq)
        {
            if (wait < 0)
                wait = latency; // new request, start counting
            if (wait == 0)
            {
                if (top->MainReadReq)
                {
                    top->MainReadDone = 1;
                    mainReads++;
                    for (int i = 0; i < 4; i++)
                        top->MainReadLine[i] = mem[top->MainReadAddr + 4 * i];
                }
                else
                {
                    top->MainWriteDone = 1;
                    if (top->MainWriteFunct3 == SW)
                        mem[top->MainWriteAddr] = top->MainWriteData;
                }
                wait = -1; // done
            }
            else
                wait--;
        }
        top->eval();
        if (top->L2Hit)
            hits++;
    }

    // one clock edge then Done signals drop again
    void tick()
    {
        runSimulation(1);
        top->MainReadDone = 0;
        top->MainWriteDone = 0;
    }

    // read a line like the L1 does: hold ReadReq until ReadDone then return the first word
    uint32_t read(uint32_t addr)
    {
        top->ReadReq = 1;
        top->ReadAddr = addr;
        busy = 0;
        respond();
        while (!top->ReadDone && busy < 100)
        {
            tick();
            busy++;
            respond();
        }
        uint32_t result = top->ReadLine[0];
        tick();
        top->ReadReq = 0;
        top->eval();
        return result;
    }

    // write like the L1 does: hold WriteReq until WriteDone
    void write(uint32_t addr, uint32_t data, int funct3)
    {
        top->WriteReq = 1;
        top->WriteAddr = addr;
        top->WriteData = data;
        top->WriteFunct3 = funct3;
        busy = 0;
        respond();
        while (!top->WriteDone && busy < 100)
        {
            tick();
            busy++;
            respond();
        }
        tick();
        top->WriteReq = 0;
        top->eval();
    }
};

// tests (cases from l2_cache_cases.md)

// 1: after reset nothing is valid so the first read goes to main_mem
TEST_F(L2CacheTestbench, ResetEmptiesCacheTest)
{
    top->ReadReq = 1;
    top->ReadAddr = 0x10000;
    top->eval();
    EXPECT_EQ(top->MainReadReq, 1);
    EXPECT_EQ(top->MainReadAddr, 0x10000u);
}

// 2, 3: a miss waits for main_mem (LATENCY 6) and passes its line up
TEST_F(L2CacheTestbench, ReadMissLatency6Test)
{
    EXPECT_EQ(read(0x10000), 0x12345678u);
    EXPECT_EQ(busy, 6);
    EXPECT_EQ(mainReads, 1);
}

// 4: the same line again is a hit, answered in L2_LATENCY (2) cycles without main_mem
TEST_F(L2CacheTestbench, ReadHitTest)
{
    read(0x10000);

    top->ReadReq = 1;
    top->ReadAddr = 0x10000;
    top->eval();
    EXPECT_EQ(top->MainReadReq, 0); // main_mem isn't asked

    EXPECT_EQ(read(0x10000), 0x12345678u);
    EXPECT_EQ(busy, 2);
    EXPECT_EQ(mainReads, 1);
}

// 5: LATENCY 12, a miss is slower but a hit still takes 2 cycles
TEST_F(L2CacheTestbench, ReadLatency12Test)
{
    latency = 12;
    EXPECT_EQ(read(0x10000), 0x12345678u);
    EXPECT_EQ(busy, 12);
    EXPECT_EQ(read(0x10000), 0x12345678u);
    EXPECT_EQ(busy, 2);
}

// 6: two lines with the same index both stay, one in each way
TEST_F(L2CacheTestbench, BothWaysTest)
{
    read(0x10000);
    read(0x12000);

    EXPECT_EQ(read(0x10000), 0x12345678u);
    EXPECT_EQ(read(0x12000), 0xCAFEF00Du);
    EXPECT_EQ(mainReads, 2);
}

// 7: a third line replaces the least recently used way
TEST_F(L2CacheTestbench, LruReplaceTest)
{
    read(0x10000);
    read(0x12000);
    read(0x10000); // 0x12000 is now the older one
    EXPECT_EQ(read(0x14000), 0x0BADF00Du);

    read(0x10000);
    EXPECT_EQ(mainReads, 3); // kept
    read(0x12000);
    EXPECT_EQ(mainReads, 4); // replaced so it misses again
}

// 8: a write always goes on to main_mem and waits for it (write-through)
TEST_F(L2CacheTestbench, WriteThroughTest)
{
    write(0x10000, 0xDEADBEEF, SW);
    EXPECT_EQ(mem[0x10000], 0xDEADBEEFu);
    EXPECT_EQ(busy, 6);
}

// 9: a write to a line the L2 holds also updates its copy
TEST_F(L2CacheTestbench, WriteHitUpdatesLineTest)
{
    read(0x10000);
    write(0x10000, 0xDEADBEEF, SW);
    EXPECT_EQ(read(0x10000), 0xDEADBEEFu);
    EXPECT_EQ(mainReads, 1); // still a hit
}

// 10: a write miss doesn't bring the line in
TEST_F(L2CacheTestbench, WriteMissNoAllocateTest)
{
    write(0x10000, 0xAA, SB);
    read(0x10000);
    EXPECT_EQ(mainReads, 1); // still a miss
}

// 11: L2Hit is high for one cycle per read hit only
TEST_F(L2CacheTestbench, L2HitCountTest)
{
    read(0x10000); // miss
    read(0x10000); // hit
    write(0x10000, 0x55, SW); // write, not counted
    read(0x10000); // hit
    EXPECT_EQ(hits, 2);
}