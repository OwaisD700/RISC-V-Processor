module core #(
    parameter DATA_WIDTH = 32,
    // x4 (tp) starts as HART_ID so each core can tell which one it is
    parameter HART_ID = 0,
    parameter ICACHE_EN = 0, // 1: instruction cache in front of a slow instruction memory
    parameter bit M_EN = 0, BINC_EN = 0,
    parameter UNCACHED_EN = 0,
    parameter PREFETCH_EN = 0,
    parameter WBUF_EN = 0,
    parameter RAS_EN = 0,
    parameter GSHARE_EN = 0
) (
    input   logic clk,
    // rst is async in pc_top but sync in state registers
    /* verilator lint_off SYNCASYNCNET */    
    input   logic rst,
    /* verilator lint_on SYNCASYNCNET */ 
    /* verilator lint_off UNUSED */
    input   logic trigger,
    /* verilator lint_on UNUSED */
    output  logic [DATA_WIDTH-1:0] a0,
    // Memory link (M1-M3 handshake, as main_mem): requests go out, done and data come in
    input logic ReadDone,  
    input logic [127:0] ReadLine,
    input logic WriteDone,
    output logic [31:0] ReadAddr,
    output logic ReadReq,
    output logic WriteReq,
    output logic [31:0] WriteAddr,
    output logic [31:0] WriteData,
    output logic [2:0] WriteFunct3,
    // Lock: raised by the core for the whole of an amoadd.w (atomic add).
    // From just before the read until its write is accepted, the arbiter
    // must not grant memory to the other core, so no other core can slip a
    // write in between the read and the write. Unused with a single core.
    output logic Lock
);

// Fetch Stage Wires
logic [31:0] PCF, PCPlus4F, InstrF;
logic PredTakenF;
logic [31:0] PredTargetF;
logic TakenE;
/* verilator lint_off UNUSED */
logic [31:0] TargetE;
/* verilator lint_on UNUSED */
logic UpdateEn;

// Hazard/Redirect wires
logic StallF, StallD, FlushD;
logic MispredictE;
logic [31:0] RedirectPCE;
logic StallE, FlushE;
logic [1:0] ForwardAE, ForwardBE;
logic StallM, FlushM, FlushW;
logic MulDivD, MulDivE, DivBusyE;
logic MulDivM /* verilator public_flat_rd */;
logic [31:0] MulDivResultE, ALUOutE;
logic MemBusyM, CacheBusyM, RmwBusyM;



// Decode Stage Wires

// outputs of if_id
logic [31:0] InstrD, PCD, PCPlus4D;
logic PredTakenD;
logic [31:0] PredTargetD;

// instruction fields
logic [4:0] Rs1D, Rs2D, RdD;
logic [2:0] funct3D;
assign Rs1D = InstrD[19:15];
assign Rs2D = InstrD[24:20];
assign RdD = InstrD[11:7];
assign funct3D = InstrD[14:12];

// register file and sign extend outputs
logic [31:0] RD1D, RD2D, ImmExtD;

// control unit outputs
logic RegWriteD, MemWriteD, MemReadD, AmoD, BincD;
logic [1:0] ResultSrcD;
logic [3:0] ALUControlD;
logic ALUSrcD, ALUSrcAD;
logic [2:0] ImmSrcD;
logic BranchD, JumpD, JalrD;

// Execute Stage

// outputs of id_ex: control
logic RegWriteE, MemWriteE, MemReadE, AmoE, BincE;
logic [1:0] ResultSrcE;
logic [3:0] ALUControlE;
logic ALUSrcE, ALUSrcAE;
logic BranchE, JumpE, JalrE;

// outputs of id_ex: data
logic [31:0] RD1E, RD2E, ImmExtE, PCE, PCPlus4E;
logic [4:0] Rs1E, Rs2E, RdE;
logic [2:0] funct3E;
logic PredTakenE;
logic [31:0] PredTargetE;

// forwarding and operand 
logic [31:0] ForwardedAE;  // forwarded RD1 (before the ALUSrcA mux)
logic [31:0] WriteDataE;  // forwarded RD2 (store data, branch unit, ALUSrc mux)
logic [31:0] SrcAE, SrcBE;

// ALU, results and branch logic
logic [31:0] ALUResultE, ExecResultE;
logic [31:0] PCTargetE;
logic BranchTakenE;

// Memory Stage
logic RegWriteM, MemWriteM, MemReadM, AmoM, BincM;
logic [31:0] ExecResultM, WriteDataM, ReadDataM;
logic [4:0] RdM;
logic [2:0] funct3M;

// Write-Back Stage
logic RegWriteW, MemReadW;
logic [31:0] ExecResultW, ReadDataW, ResultW;
logic [4:0] RdW;

// Cache Wires
logic CacheReadReq;
logic CacheWriteReq;
logic CacheReadDone;
logic CacheWriteDone;
logic [31:0] CacheReadAddr;
logic [31:0] CacheWriteAddr;
logic [31:0] CacheWriteData;
logic [2:0] CacheWriteFunct3;
logic [127:0] CacheReadLine;

// refill controller's memory side, before the write buffer
logic RcReadReq  /* verilator public_flat_rd */; 
logic RcWriteReq, RcWriteDone;
logic [31:0] RcWriteAddr, RcWriteData;
logic [2:0] RcWriteFunct3;
logic  WbufEmpty /* verilator public_flat_rd */;
logic WbufFull /* verilator public_flat_rd */;




// Fetch Stage Instantiation
pc_top #(.WIDTH(32)) pc_reg(
    .clk(clk),
    .rst(rst),
    .en(~StallF),
    .Mispredict(MispredictE),
    .RedirectPC(RedirectPCE),
    .PredTaken(PredTakenF),
    .PredTarget(PredTargetF),
    .PC(PCF),
    .PCPlus4(PCPlus4F)
);

logic ICacheBusyF;
generate
    if (ICACHE_EN == 1) begin : icache_on
        logic IReadReq, IReadDone;
        logic [31:0] IReadAddr;
        logic [127:0] IReadLine;
        /* verilator lint_off UNUSED */
        logic ICacheMiss; // read by the dashboard
        /* verilator lint_on UNUSED */

        instr_cache icache(
            .clk(clk),
            .rst(rst),
            .A(PCF),
            .RD(InstrF),
            .ICacheBusyF(ICacheBusyF),
            .ICacheMiss(ICacheMiss),
            .ReadReq(IReadReq),
            .ReadAddr(IReadAddr),
            .ReadDone(IReadDone),
            .ReadLine(IReadLine)
        );

        instr_mem_slow imem(
            .clk(clk),
            .rst(rst),
            .ReadReq(IReadReq),
            .ReadAddr(IReadAddr),
            .ReadDone(IReadDone),
            .ReadLine(IReadLine)
        );
    end else begin : icache_off
        assign ICacheBusyF = 1'b0;

        instr_mem imem(
            .A(PCF),
            .RD(InstrF)
        );
    end
endgenerate

branch_predictor #(.RAS_EN(RAS_EN), .GSHARE_EN(GSHARE_EN)) predictor(
    .clk(clk),
    .rst(rst),
    .PCF(PCF),
    .PredTakenF(PredTakenF),
    .PredTargetF(PredTargetF),
    .UpdateEn(UpdateEn),
    .UpdatePC(PCE), 
    .UpdateTaken(TakenE), 
    .UpdateTarget(PCTargetE),
    .InstrF(InstrF),
    .StallF(StallF),
    .UpdateBranch(BranchE)
);

if_id fd_pipeline_reg(
    .clk(clk),
    .rst(rst),
    .en(~StallD),
    .clr(FlushD),
    .InstrF(InstrF),
    .PCF(PCF),
    .PCPlus4F(PCPlus4F),
    .PredTakenF(PredTakenF),
    .PredTargetF(PredTargetF),
    .InstrD(InstrD),
    .PCD(PCD),
    .PCPlus4D(PCPlus4D),
    .PredTakenD(PredTakenD),
    .PredTargetD(PredTargetD)
);

// Decode Stage Instantiation
control_unit #(.M_EN(M_EN), .BINC_EN(BINC_EN)) control(
    .MulDivD(MulDivD),
    .RegWrite(RegWriteD),
    .ALUControl(ALUControlD),
    .ALUSrc(ALUSrcD),
    .ImmSrc(ImmSrcD),
    .ALUSrcA(ALUSrcAD),
    .MemWrite(MemWriteD),
    .ResultSrc(ResultSrcD),
    .op(InstrD[6:0]),
    .funct3(InstrD[14:12]),
    .funct7b5(InstrD[30]),
    .funct7(InstrD[31:25]),
    .AmoD(AmoD),
    .BincD(BincD),
    .MemRead(MemReadD),
    .Branch(BranchD),
    .Jump(JumpD),
    .Jalr(JalrD)
);

sign_ext signext(
    .Instr(InstrD),
    .ImmSrc(ImmSrcD),
    .ImmExt(ImmExtD)
);

regfile #(.DATA_WIDTH(32), .ADDR_WIDTH(5), .HART_ID(HART_ID)) rf(
    .A1(Rs1D),
    .A2(Rs2D),
    .A3(RdW),
    .WD3(ResultW),
    .WE3(RegWriteW),
    .clk(clk),
    .RD1(RD1D),
    .RD2(RD2D),
    .a0(a0)
);

id_ex de_pipeline_reg(
    .MulDivD(MulDivD),
    .MulDivE(MulDivE),
    .clk(clk),
    .rst(rst),
    .en(~StallE),
    .clr(FlushE),
    .RD1D(RD1D),
    .RD2D(RD2D),
    .ImmExtD(ImmExtD),
    .PCD(PCD),
    .PCPlus4D(PCPlus4D),
    .Rs1D(Rs1D),
    .Rs2D(Rs2D),
    .RdD(RdD),
    .funct3D(funct3D),
    .PredTakenD(PredTakenD),
    .PredTargetD(PredTargetD),
    .RegWriteD(RegWriteD),
    .ResultSrcD(ResultSrcD),
    .MemWriteD(MemWriteD),
    .MemReadD(MemReadD),
    .AmoD(AmoD),
    .BincD(BincD),
    .ALUControlD(ALUControlD),
    .ALUSrcD(ALUSrcD),
    .ALUSrcAD(ALUSrcAD),
    .BranchD(BranchD),
    .JumpD(JumpD),
    .JalrD(JalrD),
    .RD1E(RD1E),
    .RD2E(RD2E),
    .ImmExtE(ImmExtE),
    .PCE(PCE),
    .PCPlus4E(PCPlus4E),
    .Rs1E(Rs1E),
    .Rs2E(Rs2E),
    .RdE(RdE),
    .funct3E(funct3E),
    .PredTakenE(PredTakenE),
    .PredTargetE(PredTargetE),
    .RegWriteE(RegWriteE),
    .ResultSrcE(ResultSrcE),
    .MemWriteE(MemWriteE),
    .MemReadE(MemReadE),
    .AmoE(AmoE),
    .BincE(BincE),
    .ALUControlE(ALUControlE),
    .ALUSrcE(ALUSrcE),
    .ALUSrcAE(ALUSrcAE),
    .BranchE(BranchE),
    .JumpE(JumpE),
    .JalrE(JalrE)
);


// Execute Stage Instantiation

logic [31:0] ForwardMuxAE, ForwardMuxBE;
held_operands operands(
    .clk(clk),
    .rst(rst),
    .StallE(StallE),
    .ForwardedAE(ForwardMuxAE),
    .ForwardedBE(ForwardMuxBE),
    .OperandAE(ForwardedAE),
    .OperandBE(WriteDataE)
);

mux4 #(.DATA_WIDTH(32)) fwd_a_mux(
    .in0(RD1E),
    .in1(ResultW),
    .in2(ExecResultM),
    .in3(32'b0),
    .sel(ForwardAE),
    .out(ForwardMuxAE)
);

mux4 #(.DATA_WIDTH(32)) fwd_b_mux(
    .in0(RD2E),
    .in1(ResultW),
    .in2(ExecResultM),
    .in3(32'b0),
    .sel(ForwardBE),
    .out(ForwardMuxBE)
);

mux #(.DATA_WIDTH(32)) alu_src_a_mux(
    .in0(ForwardedAE),
    .in1(PCE),
    .sel(ALUSrcAE),
    .out(SrcAE)
);

mux #(.DATA_WIDTH(32)) alu_src_b_mux(
    .in0(WriteDataE),
    .in1(ImmExtE),
    .sel(ALUSrcE),
    .out(SrcBE)
);

/* verilator lint_off PINCONNECTEMPTY */
alu #(.DATA_WIDTH(32)) alu_unit(
    .SrcA(SrcAE),
    .SrcB(SrcBE),
    .ALUControl(ALUControlE),
    .ALUResult(ALUResultE),
    .Zero()
);
/* verilator lint_on PINCONNECTEMPTY */

// An older MEM request must release its forwarded operands before DIV starts.
mul_div muldiv(
    .clk(clk),
    .rst(rst),
    .MulDivE(MulDivE && !MemBusyM),
    .funct3E(funct3E),
    .SrcAE(SrcAE),
    .SrcBE(SrcBE),
    .MulDivResultE(MulDivResultE),
    .DivBusyE(DivBusyE)
);
assign ALUOutE = MulDivE ? MulDivResultE : ALUResultE;

mux4 #(.DATA_WIDTH(32)) execresult_mux(
    .in0(ALUOutE),
    .in1(AmoE ? ForwardedAE : ALUOutE),  // atomic address is rs1; WriteDataE carries rs2
    .in2(PCPlus4E),
    .in3(ImmExtE),
    .sel(ResultSrcE),
    .out(ExecResultE)
);
    
branch_unit branch(
    .RD1(ForwardedAE),
    .RD2(WriteDataE),
    .funct3(funct3E),
    .BranchTaken(BranchTakenE)
);

redirect_unit redirect(
    .BranchE(BranchE),
    .JumpE(JumpE),
    .JalrE(JalrE),
    .BranchTakenE(BranchTakenE),
    .ALUResultE(ALUResultE),
    .PCTargetE(PCTargetE),
    .PCPlus4E(PCPlus4E),
    .PredTakenE(PredTakenE),
    .PredTargetE(PredTargetE),
    .MemBusyM(MemBusyM),
    .TakenE(TakenE),
    .TargetE(TargetE),
    .MispredictE(MispredictE),
    .RedirectPCE(RedirectPCE),
    .UpdateEn(UpdateEn)
);

ex_mem em_pipeline_reg(
    .clr(FlushM),
    .MulDivE(MulDivE),
    .MulDivM(MulDivM),
    .clk(clk),
    .rst(rst),
    .en(~StallM),
    .RegWriteE(RegWriteE),
    .MemWriteE(MemWriteE),
    .MemReadE(MemReadE),
    .AmoE(AmoE),
    .BincE(BincE),
    .ExecResultE(ExecResultE),
    .WriteDataE(WriteDataE),
    .RdE(RdE),
    .funct3E(funct3E),
    .RegWriteM(RegWriteM),
    .MemWriteM(MemWriteM),
    .MemReadM(MemReadM),
    .AmoM(AmoM),
    .BincM(BincM),
    .ExecResultM(ExecResultM),
    .WriteDataM(WriteDataM),
    .RdM(RdM),
    .funct3M(funct3M)
);

assign PCTargetE = PCE + ImmExtE;

// Memory Stage Instantiation

logic [31:0] CacheReadDataM, RmwWriteDataM, RmwResultM, RmwAddrM;
logic [2:0] RmwFunct3M;
logic RmwReadM, RmwWriteM;

// the RMW sequencer owns the cache for binc and amoadd.w
logic RmwActiveM;
assign RmwActiveM = BincM || AmoM;
rmw_unit rmw(
    .clk(clk), .rst(rst), .BincM(BincM), .AmoM(AmoM), .WbufEmpty(WbufEmpty),
    .ExecResultM(ExecResultM), .RmwAddrM(RmwAddrM),
    .WriteDataM(WriteDataM), .CacheBusyM(CacheBusyM), .CacheReadDataM(CacheReadDataM),
    .RmwReadM(RmwReadM), .RmwWriteM(RmwWriteM), .RmwFunct3M(RmwFunct3M),
    .RmwWriteDataM(RmwWriteDataM), .RmwResultM(RmwResultM),
    .RmwBusyM(RmwBusyM), .Lock(Lock)
);

assign MemBusyM = CacheBusyM || RmwBusyM;
assign ReadDataM = RmwActiveM ? RmwResultM : CacheReadDataM;

data_cache #(.UNCACHED_WINDOW(UNCACHED_EN)) cache_unit(
    .clk(clk),
    .rst(rst),
    .MemRead(RmwActiveM ? RmwReadM : MemReadM),
    .MemWrite(RmwActiveM ? RmwWriteM : MemWriteM),
    .A(RmwActiveM ? RmwAddrM : ExecResultM),
    .WD(RmwActiveM ? RmwWriteDataM : WriteDataM),
    .funct3(RmwActiveM ? RmwFunct3M : funct3M),
    .RD(CacheReadDataM),
    .MemBusy(CacheBusyM),
    .ReadReq(CacheReadReq),
    .ReadAddr(CacheReadAddr),
    .ReadDone(CacheReadDone),
    .ReadLine(CacheReadLine),
    .WriteReq(CacheWriteReq),
    .WriteAddr(CacheWriteAddr),
    .WriteData(CacheWriteData),
    .WriteFunct3(CacheWriteFunct3),
    .WriteDone(CacheWriteDone)
);

refill_controller #(.PREFETCH_EN(PREFETCH_EN)) prefetch_unit(
    .clk(clk),
    .rst(rst),
    .CacheReadReq(CacheReadReq),
    .CacheReadAddr(CacheReadAddr),
    .CacheReadDone(CacheReadDone),
    .CacheReadLine(CacheReadLine),
    .CacheWriteReq(CacheWriteReq),
    .CacheWriteAddr(CacheWriteAddr),
    .CacheWriteData(CacheWriteData),
    .CacheWriteFunct3(CacheWriteFunct3),
    .CacheWriteDone(CacheWriteDone),
    .MemReadReq(RcReadReq),
    .MemReadAddr(ReadAddr),
    .MemReadDone(ReadDone),
    .MemReadLine(ReadLine),
    .MemWriteReq(RcWriteReq),
    .MemWriteAddr(RcWriteAddr),
    .MemWriteData(RcWriteData),
    .MemWriteFunct3(RcWriteFunct3),
    .MemWriteDone(RcWriteDone)
);

assign ReadReq = RcReadReq && WbufEmpty;   // a load miss waits for the buffer to empty

generate
    if(WBUF_EN == 1) begin : wbuf_on
       write_buffer #(.WBUF_DEPTH(4)) wbuf(
                    .clk(clk),
                    .rst(rst),
                    .Bypass(RmwActiveM && WbufEmpty),   // rmw needs to wait until the buffer empties to prevent deadlock
                    .WriteReqIn(RcWriteReq),
                    .WriteAddrIn(RcWriteAddr),
                    .WriteDataIn(RcWriteData),
                    .WriteFunct3In(RcWriteFunct3),
                    .WriteDoneIn(RcWriteDone),
                    .WriteReqOut(WriteReq),
                    .WriteAddrOut(WriteAddr),
                    .WriteDataOut(WriteData),
                    .WriteFunct3Out(WriteFunct3),
                    .WriteDoneOut(WriteDone),
                    .WbufEmpty(WbufEmpty),
                    .WbufFull(WbufFull)
       );
    end
    else begin : wbuf_off
        assign WriteReq = RcWriteReq;
        assign WriteAddr = RcWriteAddr;
        assign WriteData = RcWriteData;
        assign WriteFunct3 = RcWriteFunct3;
        assign RcWriteDone = WriteDone;
        assign WbufEmpty = 1'b1;     // write buffer is always empty so ReadReq can take place normally
        assign WbufFull = 1'b0;
    end
endgenerate

mem_wb mw_pipeline_reg(
    .clk(clk),
    .rst(rst),
    .en(1'b1),
    .clr(FlushW),
    .RegWriteM(RegWriteM),
    .MemReadM(MemReadM),
    .ExecResultM(ExecResultM),
    .ReadDataM(ReadDataM),
    .RdM(RdM),
    .RegWriteW(RegWriteW),
    .MemReadW(MemReadW),
    .ExecResultW(ExecResultW),
    .ReadDataW(ReadDataW),
    .RdW(RdW)
);

// Write-back Stage Instantiation

mux #(.DATA_WIDTH(32)) result_mux(
    .in0(ExecResultW),
    .in1(ReadDataW),   
    .sel(MemReadW),
    .out(ResultW)
);

// Hazard Unit Instantiation

hazard_unit hazard(
    .DivBusyE(DivBusyE),
    .FlushM(FlushM),
    .Rs1D(Rs1D),
    .Rs2D(Rs2D),
    .Rs1E(Rs1E),
    .Rs2E(Rs2E),
    .RdE(RdE),
    .MemReadE(MemReadE),
    .RdM(RdM),
    .RegWriteM(RegWriteM),
    .RdW(RdW),
    .RegWriteW(RegWriteW),
    .MispredictE(MispredictE),
    .MemBusyM(CacheBusyM),
    .RmwBusyM(RmwBusyM),
    .ICacheBusyF(ICacheBusyF),
    .ForwardAE(ForwardAE),
    .ForwardBE(ForwardBE),
    .StallF(StallF),
    .StallD(StallD),
    .StallE(StallE),
    .StallM(StallM),
    .FlushD(FlushD),
    .FlushE(FlushE),
    .FlushW(FlushW)
);

endmodule
