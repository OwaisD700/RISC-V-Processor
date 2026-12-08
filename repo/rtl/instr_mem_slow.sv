// Slow instruction memory for the instruction cache: a whole 16-byte line after LATENCY cycles
// loading as in instr_mem and handshake as the read half of main_mem
module instr_mem_slow #(
    parameter ADDRESS_WIDTH = 12, // 4kB from 0xBFC00000
    parameter LATENCY = 6
)(
    input logic clk,
    input logic rst,
    input logic ReadReq,
    /* verilator lint_off UNUSED */
    input logic [31:0] ReadAddr,
    /* verilator lint_on UNUSED */
    output logic ReadDone,
    output logic [127:0] ReadLine
);

    logic [7:0] rom_array [2**ADDRESS_WIDTH-1:0];

    initial begin
        $display("Loading slow instruction memory.");
        $readmemh("program.hex", rom_array);
    end

    logic [ADDRESS_WIDTH-1:0] a;
    assign a = ReadAddr[ADDRESS_WIDTH-1:0];

    // 16 bytes from the start of the line
    always_comb begin
        for (int i = 0; i < 16; i++)
            ReadLine[i*8 +: 8] = rom_array[a + i[ADDRESS_WIDTH-1:0]];
    end

    // count LATENCY cycles then ReadDone for one cycle (same timing as main_mem)
    logic [3:0] count;
    logic busy;
    always_ff @(posedge clk) begin
        if (rst) begin
            count <= 4'h1;
            busy <= 1'b0;
            ReadDone <= 1'b0;
        end else begin
            ReadDone <= 1'b0;
            if (!busy) begin
                count <= 4'h1;
                if (ReadReq && !ReadDone) begin
                    if (LATENCY <= 1) ReadDone <= 1'b1;
                    else busy <= 1'b1;
                end
            end else begin
                if (count < LATENCY - 1) count <= count + 4'h1;
                else begin
                    ReadDone <= 1'b1;
                    busy <= 1'b0;
                end
            end
        end
    end

endmodule
