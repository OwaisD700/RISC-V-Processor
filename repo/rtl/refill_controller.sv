// Connects the cache to the main_mem for the read path. Could consider removing later.
module refill_controller (
    input logic clk,
    input logic rst,
    input logic CacheReadReq,
    output logic MemReadReq,
    input logic [31:0] CacheReadAddr,
    output logic [31:0] MemReadAddr,
    input logic MemReadDone,
    output logic CacheReadDone,
    input logic [127:0] MemReadLine,
    output logic [127:0] CacheReadLine,

    input logic CacheWriteReq,
    output logic MemWriteReq,
    input logic [31:0] CacheWriteAddr,
    output logic [31:0] MemWriteAddr,
    input logic [31:0] CacheWriteData,
    output logic [31:0] MemWriteData,
    input logic [2:0] CacheWriteFunct3,
    output logic [2:0] MemWriteFunct3,
    input logic MemWriteDone,
    output logic CacheWriteDone
);

    assign MemReadReq = CacheReadReq;
    assign MemReadAddr = CacheReadAddr;
    assign CacheReadDone = MemReadDone;
    assign CacheReadLine = MemReadLine;
    assign MemWriteReq = CacheWriteReq;
    assign MemWriteAddr = CacheWriteAddr;
    assign MemWriteData = CacheWriteData;
    assign MemWriteFunct3 = CacheWriteFunct3;
    assign CacheWriteDone = MemWriteDone;


endmodule




