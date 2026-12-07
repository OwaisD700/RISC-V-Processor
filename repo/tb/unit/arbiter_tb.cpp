#include "testbench.h"

unsigned int ticks = 0;

class ArbiterTest : public Testbench
{
protected:
    static constexpr unsigned A0 = 0x100;   // core 0 read address
    static constexpr unsigned A1 = 0x200;   // core 1 read address

    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 1;
        top->Lock0 = 0;      top->Lock1 = 0;
        top->ReadReq0 = 0;   top->ReadReq1 = 0;
        top->WriteReq0 = 0;  top->WriteReq1 = 0;
        top->ReadAddr0 = A0; top->ReadAddr1 = A1;
        top->WriteAddr0 = 0; top->WriteAddr1 = 0;
        top->WriteData0 = 0; top->WriteData1 = 0;
        top->WriteFunct30 = 0; top->WriteFunct31 = 0;
        top->ReadDone = 0;
        top->WriteDone = 0;
        for (int i = 0; i < 4; i++){
            top->ReadLine[i] = 0;
        } 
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

    void raiseRead(int core, unsigned addr)
    {
        if (core == 0){
            top->ReadReq0 = 1; top->ReadAddr0 = addr;
        }
        else{
            top->ReadReq1 = 1; top->ReadAddr1 = addr;
        }
        top->eval();
    }

    void dropRead(int core)
    {
        if (core == 0){
            top->ReadReq0 = 0;
        }
        else{
            top->ReadReq1 = 0;
        }
        top->eval();
    }

    // one core reads on its own and finishes, leaving the arbiter idle
    void serveAlone(int core)
    {
        raiseRead(core, 0x300);
        tick();
        EXPECT_TRUE(top->ReadReq);
        top->ReadDone = 1;
        top->eval();
        tick();
        dropRead(core);
        top->ReadDone = 0;
        top->eval();
        EXPECT_FALSE(top->ReadReq);
    }

    // both cores request together: 'first' must win, then the other is served
    void tieAndDrain(int first)
    {
        int second = 1 - first;
        unsigned firstAddr = (first == 0) ? A0 : A1;
        unsigned secondAddr = (second == 0) ? A0 : A1;

        raiseRead(0, A0);
        raiseRead(1, A1);
        tick();
        EXPECT_TRUE(top->ReadReq);
        EXPECT_EQ(top->ReadAddr, firstAddr);

        top->ReadDone = 1;
        top->eval();
        EXPECT_EQ((int)top->ReadDone0, first == 0 ? 1 : 0);
        EXPECT_EQ((int)top->ReadDone1, first == 1 ? 1 : 0);
        tick();                       // grant moves on the clock after Done
        dropRead(first);
        top->ReadDone = 0;
        top->eval();

        EXPECT_TRUE(top->ReadReq);
        EXPECT_EQ(top->ReadAddr, secondAddr);
        top->ReadDone = 1;
        top->eval();
        EXPECT_EQ((int)top->ReadDone0, second == 0 ? 1 : 0);
        EXPECT_EQ((int)top->ReadDone1, second == 1 ? 1 : 0);
        tick();
        dropRead(second);
        top->ReadDone = 0;
        top->eval();
        EXPECT_FALSE(top->ReadReq);
    }
};

// 1. Reset: nothing goes down, no Done reaches either core
TEST_F(ArbiterTest, ResetIsQuiet)
{
    EXPECT_FALSE(top->ReadReq);
    EXPECT_FALSE(top->WriteReq);
    top->ReadDone = 1;
    top->WriteDone = 1;
    top->eval();
    EXPECT_FALSE(top->ReadDone0);
    EXPECT_FALSE(top->ReadDone1);
    EXPECT_FALSE(top->WriteDone0);
    EXPECT_FALSE(top->WriteDone1);
}

// 2. Core 0 alone: a read, then a write
TEST_F(ArbiterTest, Core0ReadAndWrite)
{
    raiseRead(0, A0);
    EXPECT_FALSE(top->ReadReq);          // the idle cycle: the grant is not given yet
    tick();
    EXPECT_TRUE(top->ReadReq);
    EXPECT_FALSE(top->WriteReq);
    EXPECT_EQ(top->ReadAddr, A0);

    top->ReadDone = 1;
    top->ReadLine[0] = 0xCAFEBABEu;
    top->eval();
    EXPECT_TRUE(top->ReadDone0);
    EXPECT_FALSE(top->ReadDone1);
    EXPECT_EQ(top->ReadLine0[0], 0xCAFEBABEu);
    tick();
    dropRead(0);
    top->ReadDone = 0;
    top->eval();
    EXPECT_FALSE(top->ReadReq);

    top->WriteReq0 = 1;
    top->WriteAddr0 = 0x44;
    top->WriteData0 = 0x12345678u;
    top->WriteFunct30 = 2;
    top->eval();
    tick();
    EXPECT_TRUE(top->WriteReq);
    EXPECT_FALSE(top->ReadReq);
    EXPECT_EQ(top->WriteAddr, 0x44u);
    EXPECT_EQ(top->WriteData, 0x12345678u);
    EXPECT_EQ((int)top->WriteFunct3, 2);
    top->WriteDone = 1;
    top->eval();
    EXPECT_TRUE(top->WriteDone0);
    EXPECT_FALSE(top->WriteDone1);
}

// 3. Core 1 alone: a read, then a write
TEST_F(ArbiterTest, Core1ReadAndWrite)
{
    raiseRead(1, A1);
    tick();
    EXPECT_TRUE(top->ReadReq);
    EXPECT_EQ(top->ReadAddr, A1);
    top->ReadDone = 1;
    top->ReadLine[0] = 0x0BADF00Du;
    top->eval();
    EXPECT_FALSE(top->ReadDone0);
    EXPECT_TRUE(top->ReadDone1);
    EXPECT_EQ(top->ReadLine1[0], 0x0BADF00Du);
    tick();
    dropRead(1);
    top->ReadDone = 0;
    top->eval();
    EXPECT_FALSE(top->ReadReq);

    top->WriteReq1 = 1;
    top->WriteAddr1 = 0x88;
    top->WriteData1 = 0xA5A5A5A5u;
    top->WriteFunct31 = 0;
    top->eval();
    tick();
    EXPECT_TRUE(top->WriteReq);
    EXPECT_EQ(top->WriteAddr, 0x88u);
    EXPECT_EQ(top->WriteData, 0xA5A5A5A5u);
    EXPECT_EQ((int)top->WriteFunct3, 0);
    top->WriteDone = 1;
    top->eval();
    EXPECT_FALSE(top->WriteDone0);
    EXPECT_TRUE(top->WriteDone1);
}

// 4. A tie goes to the core that was not served last (both directions)
TEST_F(ArbiterTest, TieGoesToCoreNotServedLast)
{
    serveAlone(0);
    tieAndDrain(1);      // core 0 was served last, so core 1 wins
    serveAlone(1);
    tieAndDrain(0);      // core 1 was served last, so core 0 wins
}

// 5. Both cores keep requesting: the grants alternate
TEST_F(ArbiterTest, RoundRobinAlternates)
{
    unsigned order[6];
    raiseRead(0, A0);
    raiseRead(1, A1);
    tick();
    for(int i = 0; i < 6; i++){
        ASSERT_TRUE(top->ReadReq);
        order[i] = top->ReadAddr;
        EXPECT_TRUE(order[i] == A0 || order[i] == A1);
        top->ReadDone = 1;
        top->eval();
        tick();
        top->ReadDone = 0;
        top->eval();
    }
    for(int i = 1; i < 6; i++){
        EXPECT_NE(order[i], order[i - 1]) << "transaction " << i;
    }
}

// 6. A granted core keeps the link until its done, even with the other waiting
TEST_F(ArbiterTest, GrantHeldUntilDone)
{
    raiseRead(0, A0);
    tick();                              // core 0 is granted
    raiseRead(1, A1);                    // core 1 arrives later
    for(int i = 0; i < 4; i++){
        EXPECT_TRUE(top->ReadReq);
        EXPECT_EQ(top->ReadAddr, A0) << "cycle " << i;
        EXPECT_FALSE(top->ReadDone1);
        tick();
    }
    top->ReadDone = 1;
    top->eval();
    EXPECT_TRUE(top->ReadDone0);
    EXPECT_FALSE(top->ReadDone1);
    tick();
    dropRead(0);
    top->ReadDone = 0;
    top->eval();
    EXPECT_TRUE(top->ReadReq);           // now core 1
    EXPECT_EQ(top->ReadAddr, A1);
}

// 7. Lock keeps core 1 out across core 0's read, the gap, and its write
TEST_F(ArbiterTest, LockHoldsAcrossReadGapWrite)
{
    top->Lock0 = 1;
    raiseRead(0, 0x80);
    tick();                              // core 0 is granted
    raiseRead(1, A1);                    // core 1 is waiting from here on
    EXPECT_TRUE(top->ReadReq);
    EXPECT_EQ(top->ReadAddr, 0x80u);

    top->ReadDone = 1;
    top->eval();
    EXPECT_TRUE(top->ReadDone0);
    tick();
    dropRead(0);                         // read finished, write not yet issued
    top->ReadDone = 0;
    top->eval();

    for(int i = 0; i < 3; i++){        // the gap: core 1 must not get in
        EXPECT_FALSE(top->ReadReq) << "gap cycle " << i;
        EXPECT_FALSE(top->ReadDone1);
        tick();
    }

    top->WriteReq0 = 1;
    top->WriteAddr0 = 0x80;
    top->WriteData0 = 0x55;
    top->WriteFunct30 = 2;
    top->eval();
    EXPECT_TRUE(top->WriteReq);          // core0 still holds the link
    EXPECT_EQ(top->WriteAddr, 0x80u);
    EXPECT_FALSE(top->ReadReq);
    top->WriteDone = 1;
    top->eval();
    EXPECT_TRUE(top->WriteDone0);
    tick();                              // Lock is still high this cycle
    top->WriteReq0 = 0;
    top->WriteDone = 0;
    top->eval();
    EXPECT_FALSE(top->ReadReq);          // core 1 still held off

    top->Lock0 = 0;                      // core 0 releases the lock
    top->eval();
    tick();
    EXPECT_TRUE(top->ReadReq);           // core 1 finally gets the link
    EXPECT_EQ(top->ReadAddr, A1);
}

// 8. One core reading and the other writing: only one request goes down
TEST_F(ArbiterTest, ReadAndWriteNeverTogether)
{
    raiseRead(0, A0);
    top->WriteReq1 = 1;
    top->WriteAddr1 = 0x40;
    top->WriteData1 = 0x99;
    top->WriteFunct31 = 2;
    top->eval();
    tick();
    EXPECT_NE((int)top->ReadReq, (int)top->WriteReq);   // exactly one

    bool firstWasRead = top->ReadReq;
    if (firstWasRead){
        top->ReadDone = 1;
    }
    else{
        top->WriteDone = 1;
    }
    top->eval();
    tick();
    if(firstWasRead){
        dropRead(0); top->ReadDone = 0;
    }
    else{
        top->WriteReq1 = 0; top->WriteDone = 0;
    }
    top->eval();
    EXPECT_NE((int)top->ReadReq, (int)top->WriteReq);   // now the other one
    EXPECT_EQ((int)top->ReadReq, firstWasRead ? 0 : 1);
}

// 9. Reset in the middle of a transaction leaves nothing behind
TEST_F(ArbiterTest, ResetMidTransaction)
{
    raiseRead(0, A0);
    tick();
    EXPECT_TRUE(top->ReadReq);           // core 0 is mid-transaction
    top->rst = 1;
    top->eval();
    EXPECT_FALSE(top->ReadReq);          // the grant is gone
    top->rst = 0;
    top->eval();
    dropRead(0);

    raiseRead(1, A1);                    // a fresh request is served normally
    tick();
    EXPECT_TRUE(top->ReadReq);
    EXPECT_EQ(top->ReadAddr, A1);
    top->ReadDone = 1;
    top->eval();
    EXPECT_FALSE(top->ReadDone0);
    EXPECT_TRUE(top->ReadDone1);
}

int main(int argc, char **argv){
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}