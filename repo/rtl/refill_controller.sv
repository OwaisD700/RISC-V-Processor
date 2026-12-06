// Connects the cache to the main_mem for the read path. Could consider removing later.
module refill_controller #(
    parameter PREFETCH_EN = 0
)(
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



    typedef enum [1:0] {IDLE, MISS, FETCH, HIT} pf_state;

    pf_state state, next_state;

    logic valid;
    logic [31:0] tag;
    logic [127:0] data;


    always_comb begin
        case (state)
        IDLE: begin
            if (CacheReadReq) begin
                if (valid && tag[31:4] == CacheReadAddr[31:4]) next_state = HIT;
                else next_state = MISS;
            end
            else next_state = IDLE;
        end
        MISS: begin
            if (MemReadDone) begin
                if (CacheReadAddr >= 32'h100) next_state = FETCH;
                else next_state = IDLE;
            end
            else next_state = MISS;
        end
        FETCH: begin
            if (MemReadDone) begin
                next_state = IDLE;
            end
            else next_state = FETCH;
        end
        HIT: begin
            next_state = FETCH;
        end
        endcase
    end

    always_ff @(posedge clk, posedge rst) begin
        if (rst) begin
            valid <= 0;
            state <= IDLE;
        end
        else begin
            state <= next_state;
            if (state == MISS && next_state == FETCH) begin
                tag <= CacheReadAddr + 32'h10;
                valid <= 0;
            end
            else if (state == HIT && next_state == FETCH) begin
                tag <= tag + 32'h10;
                valid <= 0;
            end
            else if (state == FETCH) begin
                if (MemReadDone) begin
                    data <= MemReadLine;
                    valid <= 1;
                end
            end
            else if (state == IDLE && MemWriteDone && CacheWriteAddr[31:4] == tag[31:4]) valid <= 0;

        end
    end

    always_comb begin
        MemReadAddr = CacheReadAddr;
        CacheReadLine = MemReadLine;
        MemWriteReq = CacheWriteReq;
        MemWriteAddr = CacheWriteAddr;
        MemWriteData = CacheWriteData;
        MemWriteFunct3 = CacheWriteFunct3;
        CacheWriteDone = MemWriteDone;
        case (state)
        IDLE: begin
            MemReadReq = 0;
            CacheReadDone = 0;
        end
        MISS: begin
            MemReadReq = 1;
            CacheReadDone = MemReadDone;
        end
        FETCH: begin
            MemReadReq = 1;
            CacheReadDone = 0;
            MemReadAddr = tag;
            MemWriteReq = 0;
            CacheWriteDone = 0;
        end
        HIT: begin
            MemReadReq = 0;
            CacheReadDone = 1;
            CacheReadLine = data;
        end
        endcase
        if (PREFETCH_EN == 0) begin
            MemReadReq = CacheReadReq;
            MemReadAddr = CacheReadAddr;
            CacheReadLine = MemReadLine;
            MemWriteReq = CacheWriteReq;
            MemWriteAddr = CacheWriteAddr;
            MemWriteData = CacheWriteData;
            MemWriteFunct3 = CacheWriteFunct3;
            CacheWriteDone = MemWriteDone;
            CacheReadDone = MemReadDone;
        end



    end

endmodule




