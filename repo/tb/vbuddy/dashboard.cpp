// Dashboard on Vbuddy based on Lab 1 counter testbench
// shows CPI, cache hit rate and mispredicts while pdf program runs

#include "verilated.h"
#include "Vtop.h"
#include "Vtop___024root.h" // lets the testbench read wires inside top and core0

#include "dashboard_metrics.h"
#include "vbuddy.cpp" // include vbuddy code
#define MAX_SIM_CYC 240000

int main(int argc, char **argv, char **env)
{
    int simcyc; // simulation clock count
    int tick;   // each clk cycle has two ticks for two edges
    DashboardMetrics metrics;

    Verilated::commandArgs(argc, argv);
    // init top verilog instance
    Vtop *top = new Vtop;

    // init Vbuddy
    if (vbdOpen() != 1)
        return (-1);
    vbdHeader("Team16:Dash");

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

        if (!top->rst)
            metrics.sample(*top->rootp);

        // ++++ Send dashboard values to Vbuddy every 1000 cycles
        if (simcyc % 1000 == 999)
        {
            int cpi = metrics.cpiHundredths(); // CPI x 100, so 2.06 shows as 0206
            int shown = cpi;         // digits show CPI x 100
            if (vbdFlag())
                shown = metrics.mispredicts; // press the button to show mispredicts instead
            vbdHex(4, shown / 1000 % 10);
            vbdHex(3, shown / 100 % 10);
            vbdHex(2, shown / 10 % 10);
            vbdHex(1, shown % 10);

            int lights = metrics.hitLights();
            vbdBar((1 << lights) - 1);

            vbdCycle(metrics.cycles);
        }

        // ---- end of Vbuddy output section

        // set up input signals of testbench
        top->rst = (simcyc < 2); // assert reset for 1st cycle

        // either simulation finished, or 'q' is pressed
        if (Verilated::gotFinish() || vbdGetkey() == 'q')
            exit(0);
    }

    vbdClose();
    exit(0);
}
