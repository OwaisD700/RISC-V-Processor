// PDF on Vbuddy based on the Lab 2 sinegen testbench

#include "verilated.h"
#include "Vtop.h"

#include "vbuddy.cpp" // include vbuddy code
#define MAX_SIM_CYC 1000000

int main(int argc, char **argv, char **env)
{
    int simcyc; // simulation clock count
    int tick;   // each clk cycle has two ticks for two edges
    bool built = false; // a0 stays 0 until the pdf is built

    Verilated::commandArgs(argc, argv);
    // init top verilog instance
    Vtop *top = new Vtop;

    // init Vbuddy
    if (vbdOpen() != 1)
        return (-1);
    vbdHeader("Team16:PDF");

    // initialize simulation inputs
    top->clk = 1;
    top->rst = 1;
    top->trigger = 0;

    // run simulation for MAX_SIM_CYC clock cycles
    for (simcyc = 0; simcyc < MAX_SIM_CYC; simcyc++)
    {
        // toggle clock
        for (tick = 0; tick < 2; tick++)
        {
            top->clk = !top->clk;
            top->eval();
        }

        // a0 is 0 until the display loop starts
        if (top->a0 != 0)
            built = true;

        // plot one pdf bin every 3 cycles (LBU, ADDI, BNE)
        if (built && simcyc % 3 == 0)
        {
            vbdPlot(top->a0, 0, 255);
            vbdCycle(simcyc);
        }

        // set up input signals of testbench
        top->rst = (simcyc < 2); // assert reset for 1st cycle

        // either simulation finished, or 'q' is pressed
        if (Verilated::gotFinish() || vbdGetkey() == 'q')
            exit(0);
    }

    vbdClose();
    exit(0);
}