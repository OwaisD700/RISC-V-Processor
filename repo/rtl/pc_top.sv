module pc_top #(
    parameter WIDTH = 32
)(
    input logic clk,
    input logic rst,
    input logic en,
    input logic Mispredict,
    input logic [WIDTH-1:0] RedirectPC,
    input logic PredTaken,
    input logic [WIDTH-1:0] PredTarget,
    
    output logic [WIDTH-1:0] PC,
    output logic [WIDTH-1:0] PCPlus4    // needed by the result mux (jal/jalr write-back)
);

    logic [WIDTH-1:0] PCNext;


    assign PCPlus4 = PC + 4;

    always_ff @(posedge clk, posedge rst) begin 
        if(rst) begin
            PC <= 32'hBFC00000;     // reset PC to the start of the instruction memory
        end
        else begin
            if (en) PC <= PCNext;
        end
    end

    always_comb begin
        if (Mispredict) PCNext = RedirectPC;
        else begin
            if (PredTaken) PCNext = PredTarget;
            else PCNext = PCPlus4;
        end
    end

endmodule
