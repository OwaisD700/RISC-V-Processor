// L2 cache: 16KB, 2-way set associative, data only
// looks like main_mem to the cache above it and like the cache to main_mem below it
module l2_cache #(
    parameter INDEX_BITS = 9, // 2^9 = 512 sets, 512 x 2 ways x 16 bytes = 16KB
    parameter L2_LATENCY = 2
)(
    input logic clk,
    input logic rst,

    // side facing the L1 (same ports as main_mem)
    input logic ReadReq,
    input logic [31:0] ReadAddr,
    output logic ReadDone,
    output logic [127:0] ReadLine,
    input logic WriteReq,
    input logic [31:0] WriteAddr,
    input logic [31:0] WriteData,
    input logic [2:0] WriteFunct3,
    output logic WriteDone,
    output logic L2Hit, // 1 for one cycle per read that hit

    // side facing main_mem (same ports as the L1)
    output logic MainReadReq,
    output logic [31:0] MainReadAddr,
    input logic MainReadDone,
    input logic [127:0] MainReadLine,
    output logic MainWriteReq,
    output logic [31:0] MainWriteAddr,
    output logic [31:0] MainWriteData,
    output logic [2:0] MainWriteFunct3,
    input logic MainWriteDone
);

    localparam ADDR_BITS = 17; // memory is 0x00000 to 0x1FFFF
    localparam SETS = 2**INDEX_BITS; // 512
    localparam TAG_BITS = ADDR_BITS - INDEX_BITS - 4; // 4

    // one request at a time (M3), so look up whichever address is asking
    /* verilator lint_off UNUSED */
    logic [31:0] A;
    /* verilator lint_on UNUSED */
    assign A = ReadReq ? ReadAddr : WriteAddr;

    // address split: tag | index | offset
    logic [3:0] offset;
    assign offset = A[3:0];

    logic [INDEX_BITS-1:0] index;
    assign index = A[INDEX_BITS+3:4]; // A[12:4]

    logic [TAG_BITS-1:0] tag;
    assign tag = A[ADDR_BITS-1:INDEX_BITS+4]; // A[16:13]

    // 2 ways each with a valid bit, tag and line (block) per set
    // valid and lru are plain bit vectors so reset can clear all 512 sets at once
    logic [SETS-1:0] valid0;
    logic [SETS-1:0] valid1;
    logic [TAG_BITS-1:0] tag0 [SETS-1:0];
    logic [TAG_BITS-1:0] tag1 [SETS-1:0];
    logic [127:0] data0 [SETS-1:0];
    logic [127:0] data1 [SETS-1:0];

    // which way to replace next
    logic [SETS-1:0] lru;

    logic hit0;
    logic hit1;
    logic hit;

    // hit if either way holds this address
    assign hit0 = valid0[index] && (tag0[index] == tag);
    assign hit1 = valid1[index] && (tag1[index] == tag);
    assign hit = hit0 || hit1;

    logic fillWay;
    // fill an empty way first, else the least recently used one
    assign fillWay = !valid0[index] ? 1'b0 : !valid1[index] ? 1'b1 : lru[index];

    logic [127:0] line;
    assign line = hit0 ? data0[index] : data1[index];

    // read miss: ask main_mem for the line, pass it up when it arrives
    assign MainReadReq = ReadReq && !hit;
    assign MainReadAddr = ReadAddr;

    // write-through: every store goes straight on to main_mem
    assign MainWriteReq = WriteReq;
    assign MainWriteAddr = WriteAddr;
    assign MainWriteData = WriteData;
    assign MainWriteFunct3 = WriteFunct3;
    assign WriteDone = MainWriteDone;

    // read hit: answer after L2_LATENCY cycles (same counting as main_mem)
    logic [3:0] count;
    logic busy;
    logic HitDone;

    always_ff @(posedge clk) begin
        if (rst) begin
            count <= 4'h1;
            busy <= 1'b0;
            HitDone <= 1'b0;
        end else begin
            HitDone <= 1'b0; // only high for one cycle
            if (!busy) begin
                count <= 4'h1;
                if (ReadReq && hit && !HitDone) begin
                    if (L2_LATENCY <= 1) HitDone <= 1'b1;
                    else busy <= 1'b1;
                end
            end else begin
                if (count < L2_LATENCY - 1) count <= count + 4'h1;
                else begin
                    HitDone <= 1'b1;
                    busy <= 1'b0;
                end
            end
        end
    end

    assign ReadDone = HitDone || MainReadDone;
    assign ReadLine = MainReadDone ? MainReadLine : line;
    assign L2Hit = HitDone;

    // store path: copy line, overwrite stored bytes (same as the L1)
    logic [127:0] newline;

    always_comb begin
        newline = line;
        case (WriteFunct3)
            3'b000: newline[offset*8 +: 8] = WriteData[7:0]; // sb
            3'b001: newline[offset[3:1]*16 +: 16] = WriteData[15:0]; // sh
            3'b010: newline[offset[3:2]*32 +: 32] = WriteData; // sw
            default: newline = line; // not a store, line unchanged
        endcase
    end

    // reset empties the cache, a fill writes the new line and a store hit updates the line
    always_ff @(posedge clk) begin
        if (rst) begin
            valid0 <= {SETS{1'b0}};
            valid1 <= {SETS{1'b0}};
        end else if (MainReadDone) begin
            if (fillWay == 1'b0) begin
                valid0[index] <= 1'b1;
                tag0[index] <= tag;
                data0[index] <= MainReadLine;
            end else begin
                valid1[index] <= 1'b1;
                tag1[index] <= tag;
                data1[index] <= MainReadLine;
            end
        end else if (MainWriteDone && hit) begin
            if (hit0)
                data0[index] <= newline;
            else
                data1[index] <= newline;
        end
    end

    // LRU: after an access the other way is the one to replace next
    always_ff @(posedge clk) begin
        if (rst)
            lru <= {SETS{1'b0}};
        else if (MainReadDone)
            lru[index] <= !fillWay; // just filled so the other way is older
        else if (HitDone || (MainWriteDone && hit))
            lru[index] <= hit0; // hit way 0 so way 1 goes next
    end

endmodule
