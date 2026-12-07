#include "testbench.h"
#include <cstdlib>

unsigned int ticks = 0;

static bool prefetchOn()
{
    const char *e = std::getenv("PREFETCH_EN");
    return (e && std::atoi(e) != 0);
}

class RefillTest : public Testbench
{
protected:
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 1;
        top->CacheReadReq = 0;
        top->CacheReadAddr = 0;
        top->MemReadDone = 0;
        for(int i = 0; i < 4; i++){
            top->MemReadLine[i] = 0;
        }
        top->CacheWriteReq = 0;
        top->CacheWriteAddr = 0;
        top->CacheWriteData = 0;
        top->CacheWriteFunct3 = 0;
        top->MemWriteDone = 0;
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

    // a line whose four words are base, base+1, base+2, base+3
    void setMemLine(unsigned base)
    {
        for(int i = 0; i < 4; i++){
            top->MemReadLine[i] = base + i;
        }
    }

    void expectCacheLine(unsigned base)
    {
        for(int i = 0; i < 4; i++){
            EXPECT_EQ(top->CacheReadLine[i], base + i) << "word " << i;
        }
    }

    // Miss on 'addr' (line aligned, >= 0x100), served from memory, ending with
    // the prefetch of addr+0x10 in flight (state FETCH).
    void missToFetch(unsigned addr, unsigned missBase)
    {
        top->CacheReadReq = 1;
        top->CacheReadAddr = addr;
        top->eval();
        EXPECT_FALSE(top->MemReadReq);          // idle cycle first
        tick();                                  // ->MISS
        EXPECT_TRUE(top->MemReadReq);
        EXPECT_EQ(top->MemReadAddr, addr);
        EXPECT_FALSE(top->CacheReadDone);
        setMemLine(missBase);
        top->MemReadDone = 1;
        top->eval();
        EXPECT_TRUE(top->CacheReadDone);         // the L1 gets its line
        expectCacheLine(missBase);
        tick();                                  // ->FETCH
        top->CacheReadReq = 0;
        top->MemReadDone = 0;
        top->eval();
        EXPECT_TRUE(top->MemReadReq);            // prefetch of the next line
        EXPECT_EQ(top->MemReadAddr, addr + 0x10);
        EXPECT_FALSE(top->CacheReadDone);
    }

    // memory answers the prefetch: Done is not passed to the L1, buffer fills
    void finishPrefetch(unsigned prefBase)
    {
        setMemLine(prefBase);
        top->MemReadDone = 1;
        top->eval();
        EXPECT_FALSE(top->CacheReadDone);        // this Done belongs to the prefetch
        tick();                                  // ->IDLE, buffer valid
        top->MemReadDone = 0;
        top->eval();
        EXPECT_FALSE(top->MemReadReq);
    }

    // L1 asks for the line in the buffer: served next cycle, then the one after
    // is prefetched (state FETCH again)
    void expectHit(unsigned addr, unsigned base)
    {
        top->CacheReadReq = 1;
        top->CacheReadAddr = addr;
        top->eval();
        EXPECT_FALSE(top->MemReadReq);
        tick();                                  // ->HIT
        EXPECT_TRUE(top->CacheReadDone);
        EXPECT_FALSE(top->MemReadReq);
        expectCacheLine(base);
        tick();                                  // ->FETCH
        top->CacheReadReq = 0;
        top->eval();
        EXPECT_TRUE(top->MemReadReq);
        EXPECT_EQ(top->MemReadAddr, addr + 0x10);
    }

    void doStore(unsigned addr)
    {
        top->CacheWriteReq = 1;
        top->CacheWriteAddr = addr;
        top->CacheWriteData = 0x77;
        top->CacheWriteFunct3 = 2;
        top->MemWriteDone = 1;
        top->eval();
        EXPECT_TRUE(top->MemWriteReq);
        EXPECT_EQ(top->MemWriteAddr, addr);
        EXPECT_TRUE(top->CacheWriteDone);
        tick();
        top->CacheWriteReq = 0;
        top->MemWriteDone = 0;
        top->eval();
    }
};

// Event 2: miss, buffer empty -> L1 served from memory, next line prefetched
TEST_F(RefillTest, MissThenPrefetchNextLine)
{
    if(!prefetchOn()){
        GTEST_SKIP();
    }
    missToFetch(0x1000, 0xA0);
    finishPrefetch(0xB0);
}

// Event 1: miss on the buffered line -> served next cycle, then N+1 fetched;
// the stream keeps going
TEST_F(RefillTest, HitServedFromBufferAndStreamContinues)
{
    if (!prefetchOn()) GTEST_SKIP();
    missToFetch(0x1000, 0xA0);
    finishPrefetch(0xB0);
    expectHit(0x1010, 0xB0);
    finishPrefetch(0xC0);
    expectHit(0x1020, 0xC0);
    finishPrefetch(0xD0);
}

// Event 3: the L1 asks while the prefetch is in flight -> waits for its Done
TEST_F(RefillTest, MissWhilePrefetchInFlightWaits)
{
    if (!prefetchOn()){
        GTEST_SKIP();
    }
    missToFetch(0x1000, 0xA0);
    top->CacheReadReq = 1;                       // the L1 asks for the line being prefetched
    top->CacheReadAddr = 0x1010;
    top->eval();
    EXPECT_FALSE(top->CacheReadDone);
    finishPrefetch(0xB0);
    top->eval();
    EXPECT_FALSE(top->CacheReadDone);            // still IDLE for one cycle
    tick();                                      // ->HIT
    EXPECT_TRUE(top->CacheReadDone);
    expectCacheLine(0xB0);
}

// Event 4: a store to the buffered line drops it
TEST_F(RefillTest, StoreToBufferedLineDropsIt)
{
    if (!prefetchOn()){
        GTEST_SKIP();
    }
    missToFetch(0x1000, 0xA0);
    finishPrefetch(0xB0);
    doStore(0x1014);                             // same line as 0x1010
    top->CacheReadReq = 1;
    top->CacheReadAddr = 0x1010;
    top->eval();
    tick();
    EXPECT_TRUE(top->MemReadReq);                // a real miss now
    EXPECT_EQ(top->MemReadAddr, 0x1010u);
    EXPECT_FALSE(top->CacheReadDone);            // not a hit
}

// A store to some other line leaves the buffer alone
TEST_F(RefillTest, StoreToOtherLineKeepsIt)
{
    if (!prefetchOn()){
        GTEST_SKIP();
    }
    missToFetch(0x1000, 0xA0);
    finishPrefetch(0xB0);
    doStore(0x3000);
    top->CacheReadReq = 1;
    top->CacheReadAddr = 0x1010;
    top->eval();
    tick();
    EXPECT_TRUE(top->CacheReadDone);             // still a hit
    expectCacheLine(0xB0);
}

// Writes are held while a prefetch is in flight, and pass in IDLE
TEST_F(RefillTest, WritesHeldDuringPrefetch)
{
    if (!prefetchOn()){
        GTEST_SKIP();
    }
    missToFetch(0x1000, 0xA0);
    top->CacheWriteReq = 1;
    top->CacheWriteAddr = 0x2000;
    top->MemWriteDone = 1;
    top->eval();
    EXPECT_FALSE(top->MemWriteReq);
    EXPECT_FALSE(top->CacheWriteDone);
    top->CacheWriteReq = 0;
    top->MemWriteDone = 0;
    top->eval();
    finishPrefetch(0xB0);
    top->CacheWriteReq = 1;
    top->eval();
    EXPECT_TRUE(top->MemWriteReq);               // passes again in IDLE
}

// The uncached window (< 0x100) is never prefetched
TEST_F(RefillTest, WindowAddressNotPrefetched)
{
    if (!prefetchOn()){
        GTEST_SKIP();
    }
    top->CacheReadReq = 1;
    top->CacheReadAddr = 0x80;
    top->eval();
    tick();                                      // ->MISS
    EXPECT_TRUE(top->MemReadReq);
    setMemLine(0xA0);
    top->MemReadDone = 1;
    top->eval();
    EXPECT_TRUE(top->CacheReadDone);
    tick();                                      // straight back to IDLE
    top->CacheReadReq = 0;
    top->MemReadDone = 0;
    top->eval();
    EXPECT_FALSE(top->MemReadReq);               // no prefetch
}

// Reset empties the buffer
TEST_F(RefillTest, ResetEmptiesBuffer)
{
    if (!prefetchOn()){
        GTEST_SKIP();
    }
    missToFetch(0x1000, 0xA0);
    finishPrefetch(0xB0);
    top->rst = 1;
    top->eval();
    top->rst = 0;
    top->eval();
    top->CacheReadReq = 1;
    top->CacheReadAddr = 0x1010;
    top->eval();
    tick();
    EXPECT_FALSE(top->CacheReadDone);            // not a hit
    EXPECT_TRUE(top->MemReadReq);
}

// PREFETCH_EN = 0: everything passes straight through, no idle cycle
TEST_F(RefillTest, PassThroughWhenOff)
{
    if (prefetchOn()){
        GTEST_SKIP();
    }
    top->CacheReadReq = 1;
    top->CacheReadAddr = 0x1000;
    top->eval();
    EXPECT_TRUE(top->MemReadReq);                // immediately
    EXPECT_EQ(top->MemReadAddr, 0x1000u);
    setMemLine(0xA0);
    top->MemReadDone = 1;
    top->eval();
    EXPECT_TRUE(top->CacheReadDone);
    expectCacheLine(0xA0);
    tick();
    top->CacheReadReq = 0;
    top->MemReadDone = 0;
    top->eval();
    EXPECT_FALSE(top->MemReadReq);               // no prefetch afterwards
    top->CacheWriteReq = 1;
    top->CacheWriteAddr = 0x44;
    top->MemWriteDone = 1;
    top->eval();
    EXPECT_TRUE(top->MemWriteReq);
    EXPECT_EQ(top->MemWriteAddr, 0x44u);
    EXPECT_TRUE(top->CacheWriteDone);
}

int main(int argc, char **argv){
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}