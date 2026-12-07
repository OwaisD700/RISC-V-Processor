module branch_predictor # (
    parameter WIDTH = 32,
    parameter ENTRIES = 16,
    parameter RAS_EN = 0,
    parameter GSHARE_EN = 0
)(
    input logic clk,
    input logic rst,
    /* verilator lint_off UNUSED */
    input logic [WIDTH-1:0] PCF,
    /* verilator lint_off UNUSED */
    input logic [WIDTH-1:0] InstrF,
    input logic StallF,
    input logic UpdateBranch,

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

    // ras
    logic [WIDTH-1:0] ras[3:0];
    logic [1:0] pointer, top;
    logic is_call, is_ret;

    // checks if it is jal/jalr and rd == 1. If rd == 1 therefore can add to stack
    assign is_call = ((InstrF[6:0] == 7'b1101111 || InstrF[6:0] == 7'b1100111) && InstrF[11:7] == 5'h1);
    // checks if it is jalr and rd == 0 (save no new return address) and rs1 == 1 (jump back to caller)
    assign is_ret = (InstrF[6:0] == 7'b1100111 && InstrF[11:7] == 5'h0 && InstrF[19:15] == 5'h1);
    assign top = pointer - 2'd1;

    always_ff @(posedge clk, posedge rst) begin
        if (rst) pointer <= 0;
        else begin
            if (!StallF && is_call) begin
                ras[pointer] <= PCF + 4;
                pointer <= pointer + 1;
            end
            else if (!StallF && is_ret) begin
                pointer <= pointer - 1;
            end
        end
    end

    //

    // gshare
    logic [3:0] ghr;
    always_ff @(posedge clk, posedge rst) begin
        if (rst) begin
            ghr <= 4'd0;
        end
        else begin
            if (UpdateEn && UpdateBranch) ghr <= {ghr[2:0], UpdateTaken}; //ghr is tracking if the updates are being taken
        end
    end

    

    assign row = PCF[5:2];
    assign hit = valid[row] && (tag[row] == PCF[31:6]);
    assign urow = UpdatePC[5:2];
    assign uhit = valid[urow] && (tag[urow] == UpdatePC[31:6]);
    
    //gshare
    logic [3:0] crow, curow;
    assign crow = (GSHARE_EN == 1) ? row ^ ghr : row;
    assign curow = (GSHARE_EN == 1) ? urow ^ ghr : urow;

    assign PredTakenF =  (RAS_EN == 1 && is_ret) ? 1 : hit && cnt[crow][1];
    assign PredTargetF = (RAS_EN == 1 && is_ret) ? ras[top] : target[row];





    typedef enum logic [1:0] {SNT, WNT, WT, ST} pred_state;
    pred_state next_state;

    always_comb begin
        case (cnt[curow])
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
                cnt[i[3:0]] <= WT;
            end
        end
        else begin
            if (UpdateEn) begin
                
                if (uhit) begin
                    cnt[curow] <= next_state;
                end
                else begin // new branch
                    if (UpdateTaken) begin
                        valid[urow] <= 1;
                        tag[urow] <= UpdatePC[31:6];
                        target[urow] <= UpdateTarget;
                        cnt[curow] <= WT;
                    end
                end
            end

        end
    end



endmodule
