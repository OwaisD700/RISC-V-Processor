module  arbiter #(

)(
    input logic clk,
    input logic rst,
    

    //Core 0 
    input logic Lock0,
    input logic [31:0] ReadAddr0,
    input logic [31:0] WriteAddr0,
    input logic [31:0] WriteData0,
    input logic [2:0] WriteFunct30,
    input logic ReadReq0,
    input logic WriteReq0,
    output logic WriteDone0,
    output logic ReadDone0,
    output logic [127:0] ReadLine0,


    // Core 1
    input logic Lock1,
    input logic [31:0] ReadAddr1,
    input logic [31:0] WriteAddr1,
    input logic [31:0] WriteData1,
    input logic [2:0] WriteFunct31,
    input logic ReadReq1,
    input logic WriteReq1,
    output logic WriteDone1,
    output logic ReadDone1,
    output logic [127:0] ReadLine1,

    // main_mem
    output logic ReadReq,
    output logic WriteReq,
    output logic [31:0] ReadAddr,
    output logic [31:0] WriteAddr,
    output logic [31:0] WriteData,
    output logic [2:0] WriteFunct3,

    input logic ReadDone,
    input logic WriteDone, 
    input logic [127:0] ReadLine
);


typedef enum [1:0] {IDLE, SERVE0, SERVE1} arb_state;
arb_state state, next_state;

logic last_served;

always_comb begin
    case (state)

        SERVE0: begin
            if (Lock0 || ((ReadReq0 || WriteReq0) && !ReadDone && !WriteDone)) next_state = SERVE0;
            else if (ReadReq1 || WriteReq1) next_state = SERVE1;
            else next_state = IDLE;
        end

        SERVE1: begin
            if (Lock1 || ((ReadReq1 || WriteReq1) && !ReadDone && !WriteDone)) next_state = SERVE1;
            else if (ReadReq0 || WriteReq0) next_state = SERVE0;
            else next_state = IDLE;  
        end
        default: begin // covers IDLE and 2'b11
        if ((last_served || (!ReadReq1 && !WriteReq1)) && (ReadReq0 || WriteReq0)) begin
            next_state = SERVE0;

        end
        else if (ReadReq1 || WriteReq1) begin
            next_state = SERVE1;
        end
        else next_state = IDLE;
        end
    endcase
end

always_comb begin

    case (state)
        SERVE0: begin
            ReadAddr = ReadAddr0;
            WriteAddr = WriteAddr0;
            WriteData = WriteData0;
            WriteFunct3 = WriteFunct30;
            ReadReq = ReadReq0;
            WriteReq = WriteReq0;
            ReadDone0 = ReadDone;
            ReadDone1 = 0;
            WriteDone0 = WriteDone;
            WriteDone1 = 0;
        end
        SERVE1: begin
            ReadAddr = ReadAddr1;
            WriteAddr = WriteAddr1;
            WriteData = WriteData1;
            WriteFunct3 = WriteFunct31;
            ReadReq = ReadReq1;
            WriteReq = WriteReq1;
            ReadDone0 = 0;
            ReadDone1 = ReadDone;
            WriteDone0 = 0;
            WriteDone1 = WriteDone;
        end
        default : begin
            ReadAddr = 32'h0;
            WriteAddr = 32'h0;
            WriteData = 32'h0;
            WriteFunct3 = 3'h0;
            // lines above are meaningless when flags are set 0
            ReadReq = 0;
            WriteReq = 0;
            ReadDone0 = 0;
            ReadDone1 = 0;
            WriteDone0 = 0;
            WriteDone1 = 0; 
        end
    endcase
    ReadLine0 = ReadLine;
    ReadLine1 = ReadLine;    
end
        



always_ff @(posedge clk, posedge rst) begin
    if (rst) begin
        last_served <= 0;
        state <= IDLE;

    end
    else begin
        state <= next_state;
        if (state != IDLE) last_served <= state[1];
    end
end
    

endmodule
