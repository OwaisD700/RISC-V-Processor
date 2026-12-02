module branch_predictor # (
    parameter WIDTH = 32,
    parameter ENTRIES = 16
)(
    input logic clk,
    input logic rst,
    /* verilator lint_off UNUSED */
    input logic [WIDTH-1:0] PCF,
    /* verilator lint_off UNUSED */

    output logic PredTakenF,
    output logic [WIDTH-1:0] PredTargetF,
    input logic UpdateEn,
    /* verilator lint_off UNUSED */
    input logic [WIDTH-1:0] UpdatePC,
    /* verilator lint_off UNUSED */
    input logic UpdateTaken,
    input logic [WIDTH-1:0] UpdateTarget  
);

    logic [1:0] cnt [ENTRIES-1:0];
    logic valid [ENTRIES-1:0];
    logic [25:0] tag [ENTRIES-1:0];
    logic [WIDTH-1:0] target [ENTRIES-1:0];
    logic [3:0] row, urow;
    logic hit, uhit;

    assign row = PCF[5:2];
    assign hit = valid[row] && (tag[row] == PCF[31:6]);
    assign PredTakenF = hit && cnt[row][1];
    assign PredTargetF = target[row];

    assign urow = UpdatePC[5:2];
    assign uhit = valid[urow] && (tag[urow] == UpdatePC[31:6]);


    typedef enum logic [1:0] {SNT, WNT, WT, ST} pred_state;
    pred_state next_state;

    always_comb begin
        case (cnt[urow])
        SNT:    if (UpdateTaken) next_state = WNT;
                else next_state = SNT;
        WNT:    if (UpdateTaken) next_state = WT;
                else next_state = SNT;
        WT:     if (UpdateTaken) next_state = ST;
                else next_state = WNT;
        ST:     if (UpdateTaken) next_state = ST;
                else next_state = WT;
        endcase
    end

    always_ff @(posedge clk, posedge rst) begin
        if (rst) begin
            for (int i = 0; i < ENTRIES; i++) begin
                valid[i[3:0]] <= 1'b0;
            end
        end
        else begin
            if (UpdateEn) begin
                
                if (uhit) begin
                    cnt[urow] <= next_state;
                end
                else begin // new branch
                    if (UpdateTaken) begin
                        valid[urow] <= 1;
                        tag[urow] <= UpdatePC[31:6];
                        target[urow] <= UpdateTarget;
                        cnt[urow] <= WT;
                    end
                end
            end

        end
    end



endmodule
