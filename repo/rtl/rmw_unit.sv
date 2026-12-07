// The MEM pipeline register holds the address and controls until RmwBusyM falls.
// Issue one load, save its result, then present one store until the cache accepts it.
module rmw_unit (
    input  logic        clk, rst,
    input  logic        BincM, AmoM, WbufEmpty,
    input  logic [31:0] ExecResultM, WriteDataM,
    input  logic        CacheBusyM,
    input  logic [31:0] CacheReadDataM,
    output logic        RmwReadM, RmwWriteM,
    output logic [2:0]  RmwFunct3M,
    output logic [31:0] RmwWriteDataM, RmwResultM, RmwAddrM,
    output logic        RmwBusyM, Lock
);
    assign RmwAddrM = ExecResultM; // EX/MEM holds the address through both phases.
    logic writing;
    logic [7:0] incrementedByte;
    assign incrementedByte = CacheReadDataM[7:0] + 8'd1;

    assign RmwReadM = !writing && (BincM || (AmoM && WbufEmpty));
    assign RmwWriteM = writing && (BincM || AmoM);
    assign RmwFunct3M = AmoM ? 3'b010 : (writing ? 3'b000 : 3'b100);
    assign RmwBusyM = (BincM || AmoM) && (!writing || CacheBusyM);
    // The atomic read must follow buffered stores; keep its grant through the write.
    assign Lock = AmoM && (WbufEmpty || writing);

    always_ff @(posedge clk) begin
        if (rst) begin
            writing <= 1'b0;
            RmwWriteDataM <= '0;
            RmwResultM <= '0;
        end else if (RmwReadM && !CacheBusyM) begin
            writing <= 1'b1;
            RmwWriteDataM <= AmoM ? CacheReadDataM + WriteDataM : {24'b0, incrementedByte};
            RmwResultM <= AmoM ? CacheReadDataM : {24'b0, incrementedByte};
        end else if (RmwWriteM && !CacheBusyM) begin
            writing <= 1'b0;
        end
    end
endmodule
