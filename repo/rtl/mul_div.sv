module mul_div (
    input  logic        clk, rst,
    input  logic        MulDivE,
    input  logic [2:0]  funct3E,
    input  logic [31:0] SrcAE, SrcBE,
    output logic [31:0] MulDivResultE,
    output logic        DivBusyE
);
    // One unsigned multiplier also produces both signed high-half variants.
    logic [63:0] product;
    logic [31:0] high_product;
    assign product = SrcAE * SrcBE;
    always_comb begin
        high_product = product[63:32];
        if ((funct3E == 3'b001 || funct3E == 3'b010) && SrcAE[31])
            high_product = high_product - SrcBE;
        if (funct3E == 3'b001 && SrcBE[31])
            high_product = high_product - SrcAE;
    end

    // Restoring division consumes one dividend bit on each of 32 clock edges.
    typedef enum logic [1:0] {IDLE, DIVIDE, READY} state_t;
    state_t state;
    logic [31:0] quotient, remainder, divisor, divide_result;
    logic [4:0] step;
    logic want_remainder, negate_result;

    logic [32:0] partial;
    logic fits;
    logic [31:0] next_quotient, next_remainder, magnitude;
    assign partial = {remainder, quotient[31]};
    assign fits = partial >= {1'b0, divisor};
    assign next_quotient = {quotient[30:0], fits};
    // A live partial remainder is less than twice the divisor, so after
    // subtraction the remainder fits in one word.
    assign next_remainder = fits ? partial[31:0] - divisor : partial[31:0];
    assign magnitude = want_remainder ? next_remainder : next_quotient;

    logic signed_op, negative_a, negative_b;
    assign signed_op = !funct3E[0];
    assign negative_a = signed_op && SrcAE[31];
    assign negative_b = signed_op && SrcBE[31];
    assign DivBusyE = state == DIVIDE ||
                      (state == IDLE && MulDivE && funct3E[2]);
    assign MulDivResultE = funct3E[2] ? divide_result :
                           (funct3E == 3'b000 ? product[31:0] : high_product);

    always_ff @(posedge clk) begin
        if (rst) begin
            state <= IDLE;
        end else begin
            case (state)
                IDLE: if (MulDivE && funct3E[2]) begin
                    if (SrcBE == 0) begin
                        divide_result <= funct3E[1] ? SrcAE : 32'hffff_ffff;
                        state <= READY;
                    end else begin
                        quotient <= negative_a ? -SrcAE : SrcAE;
                        divisor <= negative_b ? -SrcBE : SrcBE;
                        remainder <= 0;
                        step <= 0;
                        want_remainder <= funct3E[1];
                        negate_result <= funct3E[1] ? negative_a : negative_a ^ negative_b;
                        state <= DIVIDE;
                    end
                end
                DIVIDE: begin
                    quotient <= next_quotient;
                    remainder <= next_remainder;
                    step <= step + 1'b1;
                    if (step == 31) begin
                        divide_result <= negate_result ? -magnitude : magnitude;
                        state <= READY;
                    end
                end
                // The pipeline can now accept this instruction. Waiting for
                // MulDivE lets an older memory stall defer acceptance.
                READY: if (MulDivE) state <= IDLE;
                default: state <= IDLE;
            endcase
        end
    end
endmodule
