module write_buffer #(
    parameter WBUF_DEPTH = 4
)(
    input logic clk,
    input logic rst,
    input logic Bypass,   // high during binc/ammoadd: ensuring buffer is not used

    // in/out for L1 cache
    input logic WriteReqIn,
    input logic [31:0] WriteAddrIn,
    input logic [31:0] WriteDataIn,
    input logic [2:0] WriteFunct3In,
    output logic WriteDoneIn,

    // in/out for lower link
    output logic WriteReqOut,
    output logic [31:0] WriteAddrOut,
    output logic [31:0] WriteDataOut,
    output logic [2:0] WriteFunct3Out,
    input logic WriteDoneOut,

    output logic WbufEmpty,
    output logic WbufFull
);

    logic [1:0] wr_ptr, rd_ptr;  // read and write pointer for entries 0...3
    logic [2:0] count;    // counter for how many entries currently in the buffer 0...4
    logic [31:0] addr_q [WBUF_DEPTH];
    logic [31:0] data_q [WBUF_DEPTH];
    logic [2:0] funct_q [WBUF_DEPTH];
    logic doneReg;   // early acknowledgement, given one cycle after the push
    logic pop, push;


    assign WbufEmpty = (count == 3'b0);
    assign WbufFull = (count == 3'd4);

    assign push = !WbufFull && !Bypass && WriteReqIn && !doneReg; // do not push again in the same cycle doneReg is high: L1 may still hold the WriteReq from the instruction before
    assign pop = !Bypass && !WbufEmpty && WriteDoneOut;

    // outputs : If Bypass passed straight through otherwise buffered
    assign WriteReqOut = Bypass ? WriteReqIn : !WbufEmpty;
    assign WriteAddrOut = Bypass ? WriteAddrIn : addr_q[rd_ptr];
    assign WriteDataOut = Bypass ? WriteDataIn : data_q[rd_ptr];
    assign WriteFunct3Out = Bypass ? WriteFunct3In : funct_q[rd_ptr];
    assign WriteDoneIn = Bypass ? WriteDoneOut : doneReg;

    // storage
    always_ff @(posedge clk) begin
        if(push) begin
            addr_q[wr_ptr] <= WriteAddrIn;
            data_q[wr_ptr] <= WriteDataIn;
            funct_q[wr_ptr] <= WriteFunct3In;
        end
    end

    // control
    always_ff @(posedge clk or posedge rst) begin
        if(rst) begin
            wr_ptr <= 2'b0;
            rd_ptr <= 2'b0;
            count <= 3'b0;
            doneReg <= 1'b0;
        end
        else begin
            doneReg <= push;
            if(push)
                wr_ptr <= (wr_ptr == 2'd3) ? 2'd0 : wr_ptr + 1'b1;
            if(pop)
                rd_ptr <= (rd_ptr == 2'd3) ? 2'd0 : rd_ptr + 1'b1;
            case({push, pop})
                2'b10: count <= count + 1'b1;
                2'b01: count <= count - 1'b1;
                default: count <= count;     // both push and pop or neither leaves count unchanged
            endcase
        end
    end
endmodule
