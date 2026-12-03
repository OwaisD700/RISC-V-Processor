// Instruction cache: 2-way set associative, read-only, sits between fetch and instruction memory
module instr_cache #(
    parameter INDEX_BITS = 6 // 2^6 = 64 sets
)(
    // fetch side
    input logic clk,
    input logic rst,
    /* verilator lint_off UNUSED */
    input logic [31:0] A, // bottom 2 bits always 0
    /* verilator lint_on UNUSED */
    output logic [31:0] RD,
    output logic ICacheBusyF, // 1 while the instruction at A isn't in the cache
    output logic ICacheMiss, // 1 for one cycle per line fetched

    // memory side (read half of the memory link)
    output logic ReadReq,
    output logic [31:0] ReadAddr, // line address, bottom 4 bits 0
    input logic ReadDone,
    input logic [127:0] ReadLine
);

    localparam ADDR_BITS = 12; // instruction memory is 4KB
    localparam SETS = 2**INDEX_BITS; // 64
    localparam TAG_BITS = ADDR_BITS - INDEX_BITS - 4; // 2

    // address split: tag | index | offset
    logic [INDEX_BITS-1:0] index;
    assign index = A[INDEX_BITS+3:4]; // A[9:4]

    logic [TAG_BITS-1:0] tag;
    assign tag = A[ADDR_BITS-1:INDEX_BITS+4]; // A[11:10]

    // 2 ways each with a valid bit, tag and line (block) per set
    logic valid0 [SETS-1:0];
    logic valid1 [SETS-1:0];
    logic [TAG_BITS-1:0] tag0 [SETS-1:0];
    logic [TAG_BITS-1:0] tag1 [SETS-1:0];
    logic [127:0] data0 [SETS-1:0];
    logic [127:0] data1 [SETS-1:0];

    // which way to replace next
    logic lru [SETS-1:0];

    logic hit0;
    logic hit1; 
    logic hit;

    // hit if either way holds this address
    assign hit0 = valid0[index] && (tag0[index] == tag);
    assign hit1 = valid1[index] && (tag1[index] == tag);
    assign hit = hit0 || hit1;

    // a miss keeps its address until ReadDone (M1) even if a redirect moves the PC
    logic waiting;
    logic [31:0] missAddr;
    assign ReadReq = waiting || !hit; // already fetching a line or PC just missed
    assign ReadAddr = waiting ? missAddr : {A[31:4], 4'b0000};
    assign ICacheBusyF = !hit; // fetch waits while its instruction isn't here
    assign ICacheMiss = ReadDone; // one line fetched = one miss

    always_ff @(posedge clk) begin
        if (rst)
            waiting <= 1'b0;
        else if (ReadDone)
            waiting <= 1'b0;
        else if (ReadReq && !waiting) begin
            waiting <= 1'b1;
            missAddr <= ReadAddr;
        end
    end

    // the fill goes where the requested line belongs, not where the PC is now
    logic [INDEX_BITS-1:0] fillIndex;
    assign fillIndex = ReadAddr[INDEX_BITS+3:4];

    logic [TAG_BITS-1:0] fillTag;
    assign fillTag = ReadAddr[ADDR_BITS-1:INDEX_BITS+4];

    logic fillWay;
    // fill an empty way first, else the least recently used one
    assign fillWay = !valid0[fillIndex] ? 1'b0 : !valid1[fillIndex] ? 1'b1 : lru[fillIndex];

    // read path: line -> word (no bytes or halves as instructions are always whole words)
    logic [127:0] line;
    assign line = hit0 ? data0[index] : data1[index];
    assign RD = line[A[3:2]*32 +: 32];

    // reset empties the cache, a fill writes the new line
    always_ff @(posedge clk) begin
        if (rst) begin
            for (int i = 0; i < SETS; i++) begin
                valid0[i] <= 1'b0;
                valid1[i] <= 1'b0;
            end
        end else if (ReadDone) begin
            if (fillWay == 1'b0) begin
                valid0[fillIndex] <= 1'b1;
                tag0[fillIndex] <= fillTag;
                data0[fillIndex] <= ReadLine;
            end else begin
                valid1[fillIndex] <= 1'b1;
                tag1[fillIndex] <= fillTag;
                data1[fillIndex] <= ReadLine;
            end
        end
    end

    // LRU: after an access, the other way is the one to replace next
    always_ff @(posedge clk) begin
        if (rst) begin
            for (int i = 0; i < SETS; i++)
                lru[i] <= 1'b0;
        end else if (ReadDone)
            lru[fillIndex] <= !fillWay; // just filled so the other way is older
        else if (hit)
            lru[index] <= hit0; // hit way 0 so way 1 goes next
    end

endmodule
