/*
 *  Verifies the instruction cache against the cases in instr_cache_cases.md
 */

#include "testbench.h"

unsigned int ticks = 0;

class InstrCacheTestbench : public Testbench
{
protected:
    // pretend instruction memory, 4KB from 0xBFC00000
    uint32_t mem[0x1000] = {}; // indexed by the bottom 12 bits of the address
    int latency = 0;
    int wait = -1; // -1 when no request is being handled
    int busy = 0; // cycles the last fetch waited

    void initializeInputs() override
    {
        // every input to 0
        top->clk = 0;
        top->rst = 0;
        top->A = 0;
        top->ReadDone = 0;

        for (int i = 0; i < 4; i++)
            top->ReadLine[i] = 0;

        // memory from the case table
        mem[0x000] = 0x11111111;
        mem[0x004] = 0x22222222;
        mem[0x010] = 0x33333333;
        mem[0x400] = 0x44444444;
        mem[0x800] = 0x55555555;

        // empty the cache
        top->rst = 1;
        runSimulation(1);
        top->rst = 0;
    }

    // pretend memory answers: ReadDone with the line, LATENCY cycles after a request
    void respond()
    {
        top->eval();
        if (top->ReadReq)
        {
            if (wait < 0)
                wait = latency; // new request, start counting
            if (wait == 0)
            {
                top->ReadDone = 1;
                for (int i = 0; i < 4; i++)
                    top->ReadLine[i] = mem[(top->ReadAddr + 4 * i) & 0xFFF];
                wait = -1; // done
            }
            else
                wait--;
        }
        top->eval();
    }

    // one clock edge then ReadDone drops again
    void tick()
    {
        runSimulation(1);
        top->ReadDone = 0;
    }

    // fetch: return RD once ICacheBusyF drops, counting the cycles it waited
    uint32_t fetch(uint32_t addr)
    {
        top->A = addr;
        busy = 0;
        respond();
        while (top->ICacheBusyF && busy < 100)
        {
            tick();
            busy++;
            respond();
        }
        uint32_t result = top->RD;
        tick();
        return result;
    }
};

// tests (cases from instr_cache_cases.md)

// 1: after reset nothing is valid so the first fetch misses
TEST_F(InstrCacheTestbench, ResetEmptiesCacheTest)
{
    top->A = 0xBFC00000;
    top->eval();
    EXPECT_EQ(top->ReadReq, 1);
    EXPECT_EQ(top->ICacheBusyF, 1);
}

// 2: a miss asks for the start of the line
TEST_F(InstrCacheTestbench, MissAddrIsLineStartTest)
{
    top->A = 0xBFC0000C;
    top->eval();
    EXPECT_EQ(top->ReadAddr, 0xBFC00000u);
}

// 3: LATENCY 0, busy for 1 cycle then the instruction
TEST_F(InstrCacheTestbench, MissThenFillLatency0Test)
{
    EXPECT_EQ(fetch(0xBFC00000), 0x11111111u);
    EXPECT_EQ(busy, 1);
}

// 4: LATENCY 6, busy for 7 cycles then the instruction
TEST_F(InstrCacheTestbench, MissThenFillLatency6Test)
{
    latency = 6;
    EXPECT_EQ(fetch(0xBFC00000), 0x11111111u);
    EXPECT_EQ(busy, 7);
}

// 5: another word in the same line is already there
TEST_F(InstrCacheTestbench, SameLineHitsTest)
{
    fetch(0xBFC00000);
    EXPECT_EQ(fetch(0xBFC00004), 0x22222222u);
    EXPECT_EQ(busy, 0);
}

// 6: the next line is a new miss
TEST_F(InstrCacheTestbench, NextLineMissesTest)
{
    fetch(0xBFC00000);
    top->A = 0xBFC00010;
    top->eval();
    EXPECT_EQ(top->ReadReq, 1);
    EXPECT_EQ(top->ReadAddr, 0xBFC00010u);
}

// 7: two lines with the same index both stay, one in each way
TEST_F(InstrCacheTestbench, BothWaysTest)
{
    fetch(0xBFC00000);
    fetch(0xBFC00400);

    EXPECT_EQ(fetch(0xBFC00000), 0x11111111u);
    EXPECT_EQ(busy, 0);
    EXPECT_EQ(fetch(0xBFC00400), 0x44444444u);
    EXPECT_EQ(busy, 0);
}

// 8: a third line replaces the least recently used way
TEST_F(InstrCacheTestbench, LruReplaceTest)
{
    fetch(0xBFC00000);
    fetch(0xBFC00400);
    fetch(0xBFC00000); // 0xBFC00400 is now the older one
    EXPECT_EQ(fetch(0xBFC00800), 0x55555555u);

    EXPECT_EQ(fetch(0xBFC00000), 0x11111111u);
    EXPECT_EQ(busy, 0); // kept
    fetch(0xBFC00400);
    EXPECT_GT(busy, 0); // replaced so it misses again
}

// 9: four instructions in one line, only the first misses
TEST_F(InstrCacheTestbench, SequentialFetchTest)
{
    latency = 6;
    int misses = 0;
    for (uint32_t pc = 0xBFC00000; pc < 0xBFC00010; pc += 4)
    {
        fetch(pc);
        if (busy > 0)
            misses++;
    }
    EXPECT_EQ(misses, 1);
}

// 10: ICacheMiss is high for one cycle per line fetched
TEST_F(InstrCacheTestbench, ICacheMissCountTest)
{
    latency = 6;
    int count = 0;
    top->A = 0xBFC00000;
    for (int i = 0; i < 20; i++)
    {
        respond();
        if (top->ICacheMiss)
            count++;
        tick();
    }
    EXPECT_EQ(count, 1);
}

// 11: a redirect during a miss doesn't change the request until ReadDone (M1)
TEST_F(InstrCacheTestbench, RedirectDuringMissTest)
{
    latency = 6;
    top->A = 0xBFC00000;
    respond();
    tick();
    respond();
    tick();

    top->A = 0xBFC00400; // the PC moves while the first line is still coming
    respond();
    while (!top->ReadDone)
    {
        EXPECT_EQ(top->ReadAddr, 0xBFC00000u);
        tick();
        respond();
    }
    EXPECT_EQ(top->ReadAddr, 0xBFC00000u);
    tick();

    EXPECT_EQ(fetch(0xBFC00400), 0x44444444u);
    EXPECT_GT(busy, 0); // a new miss for the new PC
}

// 12: a hit never stalls fetch
TEST_F(InstrCacheTestbench, HitNotBusyTest)
{
    fetch(0xBFC00000);
    top->A = 0xBFC00000;
    top->eval();
    EXPECT_EQ(top->ICacheBusyF, 0);
}