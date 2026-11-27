`include "clock.sv"

module CPU (
    input CLK, 
    input RESET, 
    input RXD, 
    output TXD
); 
    
    logic [31:0] MEM [0:255];
    logic [31:0] PC;
    logic [31:0] instr;
    
    logic isALURegInstr;
    assign isALURegInstr = (instr[6:0] == 7'b0110011);
    logic isALUImmInstr;
    assign isALUImmInstr = (instr[6:0] == 7'b0010011);
    logic isBranchInstr;
    assign isBranchInstr = (instr[6:0] == 7'b1100011);
    logic isJALRInstr;
    assign isJALRInstr = (instr[6:0] == 7'b1100111);
    logic isJALInstr;
    assign isJALInstr = (instr[6:0] == 7'b1101111);
    logic isAUIPCInstr;
    assign isAUIPCInstr = (instr[6:0] == 7'b0010111);
    logic isLUIInstr;
    assign isLUIInstr = (instr[6:0] == 7'b0110111);
    logic isLoadInstr;
    assign isLoadInstr = (instr[6:0] == 7'b0000011);
    logic isStoreInstr;
    assign isStoreInstr = (instr[6:0] == 7'b0100011);
    logic isSYSTEMInstr;
    assign isSYSTEMInstr = (instr[6:0] == 7'b1110011);

    logic [31:0] Uimm;
    assign Uimm = {instr[31], instr[30:12], {12{1'b0}}};
    logic [31:0] Iimm;
    assign Iimm = {{21{instr[31]}}, instr[30:20]};
    logic [31:0] Simm;
    assign Simm = {{21{instr[31]}}, instr[30:25],instr[11:7]};
    logic [31:0] Bimm;
    assign Bimm = {{20{instr[31]}}, instr[7],instr[30:25],instr[11:8],1'b0};
    logic [31:0] Jimm;
    assign Jimm = {{12{instr[31]}}, instr[19:12],instr[20],instr[30:21],1'b0};

    // setting up the registers we use for instructions
    logic [4:0] rs1Id;
    assign rs1Id = instr[19:15];
    logic [4:0] rs2Id;
    assign rs2Id = instr[24:20];
    logic [4:0] rdId;
    assign rdId = instr[11:7];
    logic [31:0] rs1;
    logic [31:0] rs2;


    logic [2:0] funct3;
    assign funct3 = instr[14:12];
    logic [6:0] funct7;
    assign funct7 = instr[31:25];

    // setting up the registers for the CPU 
    logic [31:0] cpuRegisters [0:31];

    // writeback register and signal indicating whether we should write back 
    logic [31:0] writeBackData;
    logic shouldWriteBack; // 0 if we shouldn't write back, 1 if we should.
    assign writeBackData = 32'd0;
    assign shouldWriteBack = 1'b0;


    localparam [31:0] NOP = 32'h00000013;

    localparam FETCH_INSTR = 0; 
    localparam FETCH_REGS = 1; 
    localparam EXECUTE = 2; 
    logic [1:0] state = FETCH_INSTR;

    always_ff @(posedge CLK) begin
        if (RESET) begin
            PC <= 0; 
            state <= FETCH_INSTR; 
            instr <= NOP; 
        end else begin 
            // in the case we need to write back data
            // and register we want to write data back to isn't x0
            // then store the data in that register.
            if (shouldWriteBack && rdId != 0) begin
                cpuRegisters[rdId] <= writeBackData; 
            end 

            case(state) 
                FETCH_INSTR: begin 
                    instr <= MEM[PC]; 
                    state <= FETCH_REGS; 
                end 
                FETCH_REGS: begin 
                    rs1 <= cpuRegisters[rs1Id]; 
                    rs2 <= cpuRegisters[rs2Id];
                    state <= EXECUTE; 
                end 
                EXECUTE: begin 
                    if (!isSYSTEMInstr) begin 
                        PC <= PC + 1; 
                    end 
                    state <= FETCH_INSTR; 
                end 
            endcase
        end
    end 


endmodule