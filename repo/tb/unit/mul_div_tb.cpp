#include "base_testbench.h"

#include <cstdint>
#include <random>

unsigned int ticks = 0;

class MulDivTestbench : public BaseTestbench {
protected:
    void tick()
    {
        top->clk = 0;
        top->eval();
        top->clk = 1;
        top->eval();
    }

    void initializeInputs() override
    {
        top->rst = 1;
        top->MulDivE = 0;
        top->funct3E = 0;
        top->SrcAE = 0;
        top->SrcBE = 0;
        tick();
        top->rst = 0;
    }

    static uint32_t model(unsigned op, uint32_t a, uint32_t b)
    {
        const int64_t sa = static_cast<int32_t>(a);
        const int64_t sb = static_cast<int32_t>(b);
        switch (op) {
        case 0: return uint32_t(uint64_t(a) * b);
        case 1: return uint32_t(uint64_t(sa * sb) >> 32);
        case 2: return uint32_t(uint64_t(sa * int64_t(b)) >> 32);
        case 3: return uint32_t((uint64_t(a) * b) >> 32);
        case 4: return b ? uint32_t(sa / sb) : UINT32_MAX;
        case 5: return b ? a / b : UINT32_MAX;
        case 6: return b ? uint32_t(sa % sb) : a;
        default: return b ? a % b : a;
        }
    }

    void check(unsigned op, uint32_t a, uint32_t b)
    {
        SCOPED_TRACE(::testing::Message() << "funct3=" << op << " a=" << a << " b=" << b);
        top->MulDivE = 1;
        top->funct3E = op;
        top->SrcAE = a;
        top->SrcBE = b;
        top->eval();
        if (op >= 4) {
            ASSERT_TRUE(top->DivBusyE);
            // Once accepted the operation must finish using the original operands.
            tick();
            top->SrcAE = ~a;
            top->SrcBE = ~b;
            for (unsigned i = 0; i < 33 && top->DivBusyE; ++i)
                tick();
        }
        ASSERT_FALSE(top->DivBusyE);
        EXPECT_EQ(top->MulDivResultE, model(op, a, b));
        tick();
    }
};

TEST_F(MulDivTestbench, AllOperationsAgainstSoftware)
{
    const uint32_t edge[] = {0, 1, 2, 7, 0x40000000u, 0x7fffffffu, 0x80000000u, 0xfffffffeu, UINT32_MAX};
    std::mt19937 random(0x16);
    for (unsigned op = 0; op < 8; ++op) {
        for (auto a : edge)
            for (auto b : edge)
                check(op, a, b);
        for (unsigned i = 0; i < 256; ++i) {
            auto a = random();
            auto b = random();
            check(op, a, b);
        }
    }
}

TEST_F(MulDivTestbench, ResetCancelsOutstandingDivision)
{
    top->MulDivE = 1;
    top->funct3E = 4;
    top->SrcAE = 100;
    top->SrcBE = 3;
    tick();
    tick();
    EXPECT_TRUE(top->DivBusyE);
    top->rst = 1;
    top->MulDivE = 0;
    tick();
    EXPECT_FALSE(top->DivBusyE);
    top->rst = 0;
    check(4, 99, 11);
}
