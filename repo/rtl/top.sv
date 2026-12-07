module top #(
    parameter DATA_WIDTH = 32,
    parameter ICACHE_EN = 0,
    parameter bit M_EN = 0, BINC_EN = 0,
    parameter L2_EN = 0,
    parameter PREFETCH_EN = 0,
    parameter WBUF_EN = 0,
    parameter N_CORES = 1,
    parameter RAS_EN = 0,
    parameter GSHARE_EN = 0
) (
    input   logic clk,
    // rst is async in pc_top but sync in state registers
    /* verilator lint_off SYNCASYNCNET */    
    input   logic rst,
    /* verilator lint_on SYNCASYNCNET */ 
    /* verilator lint_off UNUSED */
    input   logic trigger,
    /* verilator lint_on UNUSED */
    output  logic [DATA_WIDTH-1:0] a0   
);

// lower link: what the L2 / main_mem below listens to (the benchmark reads these by name)
logic ReadReq /* verilator public_flat_rd */;
logic ReadDone /* verilator public_flat_rd */;
logic WriteReq /* verilator public_flat_rd */;
logic WriteDone /* verilator public_flat_rd */;
logic [31:0] ReadAddr, WriteAddr, WriteData;
logic [127:0] ReadLine;
logic [2:0] WriteFunct3;

// core 0's own link
logic ReadReq0, WriteReq0, ReadDone0, WriteDone0;
logic [31:0] ReadAddr0, WriteAddr0, WriteData0;
logic [127:0] ReadLine0;
logic [2:0] WriteFunct30;

// core 0's Lock; only the arbiter uses it
/* verilator lint_off UNUSED */
logic Lock0;
/* verilator lint_on UNUSED */

core #(.HART_ID(0), .ICACHE_EN(ICACHE_EN), .M_EN(M_EN), .BINC_EN(BINC_EN), .UNCACHED_EN(N_CORES == 2), .PREFETCH_EN(PREFETCH_EN), .WBUF_EN(WBUF_EN), .RAS_EN(RAS_EN), .GSHARE_EN(GSHARE_EN)) core0(
    .clk(clk),
    .rst(rst),
    .trigger(trigger),
    .ReadDone(ReadDone0),
    .ReadLine(ReadLine0),
    .WriteDone(WriteDone0),
    .ReadAddr(ReadAddr0),
    .ReadReq(ReadReq0),
    .WriteReq(WriteReq0),
    .WriteAddr(WriteAddr0),
    .WriteData(WriteData0),
    .WriteFunct3(WriteFunct30),
    .a0(a0),
    .Lock(Lock0)
);

generate
    if(N_CORES == 1) begin : single_core
        assign ReadReq = ReadReq0;
        assign ReadAddr = ReadAddr0;
        assign WriteReq = WriteReq0;
        assign WriteAddr = WriteAddr0;
        assign WriteData = WriteData0;
        assign WriteFunct3 = WriteFunct30;
        assign ReadDone0 = ReadDone;
        assign ReadLine0 = ReadLine;
        assign WriteDone0 = WriteDone;
    end
    else begin : dual_core
        // core 1's own link
        logic ReadReq1, WriteReq1, ReadDone1, WriteDone1;
        logic [31:0] ReadAddr1, WriteAddr1, WriteData1;
        logic [127:0] ReadLine1;
        logic [2:0] WriteFunct31;
        logic Lock1;
        /* verilator lint_off UNUSED */
        logic [31:0] a01;
        /* verilator lint_on UNUSED */
        core #(.HART_ID(1), .ICACHE_EN(ICACHE_EN), .M_EN(M_EN), .BINC_EN(BINC_EN), .UNCACHED_EN(N_CORES == 2), .PREFETCH_EN(PREFETCH_EN), .WBUF_EN(WBUF_EN), .RAS_EN(RAS_EN), .GSHARE_EN(GSHARE_EN)) core1(
            .clk(clk),
            .rst(rst),
            .trigger(trigger),
            .ReadDone(ReadDone1),
            .ReadLine(ReadLine1),
            .WriteDone(WriteDone1),
            .ReadAddr(ReadAddr1),
            .ReadReq(ReadReq1),
            .WriteReq(WriteReq1),
            .WriteAddr(WriteAddr1),
            .WriteData(WriteData1),
            .WriteFunct3(WriteFunct31),
            .a0(a01),
            .Lock(Lock1)
        );
        arbiter arb(
            .clk(clk),
            .rst(rst),

            // Core 0
            .Lock0(Lock0),
            .ReadAddr0(ReadAddr0),
            .WriteAddr0(WriteAddr0),
            .WriteData0(WriteData0),
            .WriteFunct30(WriteFunct30),
            .ReadReq0(ReadReq0),
            .WriteReq0(WriteReq0),
            .WriteDone0(WriteDone0),
            .ReadDone0(ReadDone0),
            .ReadLine0(ReadLine0),

            // Core 1
            .Lock1(Lock1),
            .ReadAddr1(ReadAddr1),
            .WriteAddr1(WriteAddr1),
            .WriteData1(WriteData1),
            .WriteFunct31(WriteFunct31),
            .ReadReq1(ReadReq1),
            .WriteReq1(WriteReq1),
            .WriteDone1(WriteDone1),
            .ReadDone1(ReadDone1),
            .ReadLine1(ReadLine1),

            // main_mem
            .ReadReq(ReadReq),
            .WriteReq(WriteReq),
            .ReadAddr(ReadAddr),
            .WriteAddr(WriteAddr),
            .WriteData(WriteData),
            .WriteFunct3(WriteFunct3),
            .ReadDone(ReadDone),
            .WriteDone(WriteDone),
            .ReadLine(ReadLine)
        );
    end
endgenerate

generate
    if (L2_EN == 1) begin : l2_on
        // the L2 sits between the core and main_mem
        logic MainReadReq, MainReadDone, MainWriteReq, MainWriteDone;
        logic [31:0] MainReadAddr, MainWriteAddr, MainWriteData;
        logic [127:0] MainReadLine;
        logic [2:0] MainWriteFunct3;
        /* verilator lint_off UNUSED */
        logic L2Hit; // read by the dashboard
        /* verilator lint_on UNUSED */

        l2_cache l2(
            .clk(clk),
            .rst(rst),
            .ReadReq(ReadReq),
            .ReadAddr(ReadAddr),
            .ReadDone(ReadDone),
            .ReadLine(ReadLine),
            .WriteReq(WriteReq),
            .WriteAddr(WriteAddr),
            .WriteData(WriteData),
            .WriteFunct3(WriteFunct3),
            .WriteDone(WriteDone),
            .L2Hit(L2Hit),
            .MainReadReq(MainReadReq),
            .MainReadAddr(MainReadAddr),
            .MainReadDone(MainReadDone),
            .MainReadLine(MainReadLine),
            .MainWriteReq(MainWriteReq),
            .MainWriteAddr(MainWriteAddr),
            .MainWriteData(MainWriteData),
            .MainWriteFunct3(MainWriteFunct3),
            .MainWriteDone(MainWriteDone)
        );

        main_mem main_mem_unit(
            .clk(clk),
            .rst(rst),
            .ReadAddr(MainReadAddr),
            .ReadReq(MainReadReq),
            .WriteReq(MainWriteReq),
            .WriteAddr(MainWriteAddr),
            .WriteData(MainWriteData),
            .WriteFunct3(MainWriteFunct3),
            .ReadDone(MainReadDone),
            .ReadLine(MainReadLine),
            .WriteDone(MainWriteDone)
        );
    end else begin : l2_off
        main_mem main_mem_unit(
            .clk(clk),
            .rst(rst),
            .ReadAddr(ReadAddr),
            .ReadReq(ReadReq),
            .WriteReq(WriteReq),
            .WriteAddr(WriteAddr),
            .WriteData(WriteData),
            .WriteFunct3(WriteFunct3),
            .ReadDone(ReadDone),
            .ReadLine(ReadLine),
            .WriteDone(WriteDone)
        );
    end
endgenerate

endmodule
