module top #(
    parameter DATA_WIDTH = 32,
    parameter ICACHE_EN = 0,
    parameter bit M_EN = 0, BINC_EN = 0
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

logic ReadReq, ReadDone, WriteReq, WriteDone;
logic [31:0] ReadAddr, WriteAddr, WriteData;
logic [127:0] ReadLine;
logic [2:0] WriteFunct3;

// Lock has no consumer until the arbiter exists
/* verilator lint_off UNUSED */
logic Lock;
/* verilator lint_on UNUSED */

core #(.HART_ID(0), .ICACHE_EN(ICACHE_EN), .M_EN(M_EN), .BINC_EN(BINC_EN)) core0(
    .clk(clk),
    .rst(rst),
    .trigger(trigger),
    .ReadDone(ReadDone),
    .ReadLine(ReadLine),
    .WriteDone(WriteDone),
    .ReadAddr(ReadAddr),
    .ReadReq(ReadReq),
    .WriteReq(WriteReq),
    .WriteAddr(WriteAddr),
    .WriteData(WriteData),
    .WriteFunct3(WriteFunct3),
    .a0(a0),
    .Lock(Lock)
);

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

endmodule
