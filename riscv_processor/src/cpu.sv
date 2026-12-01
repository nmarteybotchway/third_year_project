module CPU (
    input clk,
    input reset,
    input rxd,
    output txd,
    output logic [31:0] addressToRead,
    output logic readMem,
    input  logic [31:0] readData,
    output logic [31:0] dataToWrite,
    output logic [3:0] byteToWriteMask
); 
    import enums_pkg::*;

    logic [31:0] pc;
    logic [31:0] instr;
    
    logic isAluRegInstr;
    assign isAluRegInstr = (instr[6:0] == 7'b0110011);
    logic isAluImmInstr;
    assign isAluImmInstr = (instr[6:0] == 7'b0010011);
    logic isBranchInstr;
    assign isBranchInstr = (instr[6:0] == 7'b1100011);
    logic isJalrInstr;
    assign isJalrInstr = (instr[6:0] == 7'b1100111) && (instr[14:12] == 3'b000);
    logic isJalInstr;
    assign isJalInstr = (instr[6:0] == 7'b1101111);
    logic isAuipcInstr;
    assign isAuipcInstr = (instr[6:0] == 7'b0010111);
    logic isLuiInstr;
    assign isLuiInstr = (instr[6:0] == 7'b0110111);
    logic isLoadInstr;
    assign isLoadInstr = (instr[6:0] == 7'b0000011) &&
                         ((instr[14:12] <= 3'b010) ||
                          (instr[14:12] == 3'b100) || (instr[14:12] == 3'b101));
    logic isStoreInstr;
    assign isStoreInstr = (instr[6:0] == 7'b0100011) && (instr[14:12] <= 3'b010);
    logic isSystemInstr;
    assign isSystemInstr = (instr[6:0] == 7'b1110011);

    logic [31:0] uImm;
    assign uImm = {instr[31], instr[30:12], {12{1'b0}}};
    logic [31:0] iImm;
    assign iImm = {{21{instr[31]}}, instr[30:20]};
    logic [31:0] sImm;
    assign sImm = {{21{instr[31]}}, instr[30:25],instr[11:7]};
    logic [31:0] bImm;
    assign bImm = {{20{instr[31]}}, instr[7],instr[30:25],instr[11:8],1'b0};
    logic [31:0] jImm;
    assign jImm = {{12{instr[31]}}, instr[19:12],instr[20],instr[30:21],1'b0};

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

    alu_operator aluOp;
    // A valid ALU instruction can write its result during EXECUTE.
    logic isValidAluInstr;
    logic [31:0] aluOperandB, aluResult, mulResult, divResult, writeBackData;
    logic aluCarry;
    multiplier_operator mulOp;
    logic isMultiplyInstr;
    division_operator divOp;
    logic isDivideInstr, divStart, divBusy, divDone;
    logic [31:0] divAluOperandA, divAluOperandB;
    
    // The predicate for branch instructions
    logic takeBranch;
    always_comb begin
        case(funct3)
        3'b000: takeBranch = (rs1 == rs2);
        3'b001: takeBranch = (rs1 != rs2);
        3'b100: takeBranch = (signed'(rs1) < signed'(rs2));
        3'b101: takeBranch = (signed'(rs1) >= signed'(rs2));
        3'b110: takeBranch = (rs1 < rs2);
        3'b111: takeBranch = (rs1 >= rs2);
        default: takeBranch = 1'b0;
        endcase
    end

    always_comb begin
        isValidAluInstr = isAluRegInstr || isAluImmInstr;
        case (funct3)
            3'b000: begin
                aluOp = ALU_ADD;
                if (isAluRegInstr && funct7 == 7'b0100000)
                    aluOp = ALU_SUB;
            end
            3'b001: aluOp = ALU_SLL;
            3'b010: aluOp = ALU_SLT;
            3'b011: aluOp = ALU_SLTU;
            3'b100: aluOp = ALU_XOR;
            3'b101: begin
                aluOp = ALU_SRL;
                if (funct7 == 7'b0100000)
                    aluOp = ALU_SRA;
            end
            3'b110: aluOp = ALU_OR;
            3'b111: aluOp = ALU_AND;
            default: begin
                aluOp = ALU_ADD;
                isValidAluInstr = 1'b0;
            end
        endcase

        // Register operations and immediate shifts encode an operation in funct7.
        if (isAluRegInstr || (isAluImmInstr && (funct3 == 3'b001 || funct3 == 3'b101)))
            isValidAluInstr = (funct7 == 7'b0000000) ||
                              (funct7 == 7'b0100000 &&
                               (aluOp == ALU_SUB || aluOp == ALU_SRA));
    end

    // For shift immediates, the shifter consumes only the low five bits.
    assign aluOperandB = isAluImmInstr ? iImm : rs2;

    alu integerAlu (
        .operandA(divBusy ? divAluOperandA : rs1),
        .operandB(divBusy ? divAluOperandB : aluOperandB),
        .aluOp(divBusy ? ALU_SUB : aluOp),
        .result(aluResult),
        .carryOut(aluCarry)
    );

    // funct3 values 0 through 3 encode multiply; 4 through 7 encode divide/remainder.
    assign isMultiplyInstr = isAluRegInstr && (funct7 == 7'b0000001) && !funct3[2];
    always_comb begin
        case (funct3)
            3'b001: mulOp = MULH;
            3'b010: mulOp = MULHSU;
            3'b011: mulOp = MULHU;
            default: mulOp = MUL;
        endcase
    end

    multiplier integerMultiplier (
        .operandA(rs1),
        .operandB(rs2),
        .mulOp(mulOp),
        .result(mulResult)
    );

    assign isDivideInstr = isAluRegInstr && (funct7 == 7'b0000001) && funct3[2];
    always_comb begin
        case (funct3)
            3'b101: divOp = DIVU;
            3'b110: divOp = REM;
            3'b111: divOp = REMU;
            default: divOp = DIV;
        endcase
    end

    divider integerDivider (
        .clk(clk),
        .reset(reset),
        .start(divStart),
        .operandA(rs1),
        .operandB(rs2),
        .divOp(divOp),
        .aluOperandA(divAluOperandA),
        .aluOperandB(divAluOperandB),
        .difference(aluResult),
        .carry(aluCarry),
        .result(divResult),
        .busy(divBusy),
        .done(divDone)
    );

    logic [31:0] nextPc;
    always_comb begin
        case (1'b1)
            isJalInstr:  nextPc = pc + jImm;
            isJalrInstr: nextPc = (rs1 + iImm) & 32'hFFFFFFFE;
            (isBranchInstr && takeBranch): nextPc = pc+bImm;
            default:     nextPc = pc + 32'd4;
        endcase
    end

    always_comb begin
        if (isJalInstr || isJalrInstr)
            writeBackData = pc + 32'd4;
        else if (isDivideInstr)
            writeBackData = divResult;
        else if (isMultiplyInstr)
            writeBackData = mulResult;
        else if (isLuiInstr)
            writeBackData = uImm;
        else if (isAuipcInstr)
            writeBackData = pc + uImm;
        else if (isValidAluInstr)
            writeBackData = aluResult;
        else if (isLoadInstr)
            writeBackData = loadData;
        else
            writeBackData = 32'd0;
    end

    localparam [31:0] NOP = 32'h00000013;

    // should refactor to be enum
    localparam FETCH_INSTR = 0;
    localparam WAIT_INSTR = 1;
    localparam FETCH_REGS = 2;
    localparam EXECUTE = 3;
    localparam LOAD = 4;
    localparam WAIT_DATA = 5;
    localparam STORE = 6;

    logic [2:0] state = FETCH_INSTR;
    logic [31:0] loadStoreAddress, loadData;
    logic [3:0] storeByteMask;
    logic writeBackEn;

    assign loadStoreAddress = rs1 + (isStoreInstr ? sImm : iImm);
    assign addressToRead = (state == FETCH_INSTR || state == WAIT_INSTR)
                         ? pc : loadStoreAddress;
    assign readMem = ((state == FETCH_INSTR) || (state == LOAD)) && !reset;
    assign byteToWriteMask = (state == STORE && isStoreInstr && !reset)
                           ? storeByteMask : 4'b0000;
    assign writeBackEn = (state == WAIT_DATA) ||
                         ((state == EXECUTE) &&
                          (isValidAluInstr || isMultiplyInstr || (isDivideInstr && divDone) ||
                           isJalInstr || isJalrInstr || isLuiInstr || isAuipcInstr));

    load_store_unit loadStoreUnit (
        .address(loadStoreAddress),
        .memReadData(readData),
        .storeData(rs2),
        .funct3(funct3),
        .loadData(loadData),
        .dataToWrite(dataToWrite),
        .storeByteMask(storeByteMask)
    );
    // During the done pulse, retire the instruction without starting it again.
    assign divStart = (state == EXECUTE) && isDivideInstr && !divBusy && !divDone;

    always_ff @(posedge clk) begin
        if (reset) begin
            pc <= 0;
            state <= FETCH_INSTR; 
            instr <= NOP; 
        end else begin 
            if (writeBackEn && rdId != 0)
                cpuRegisters[rdId] <= writeBackData;

            case(state) 
                FETCH_INSTR: begin
                    state <= WAIT_INSTR;
                end
                WAIT_INSTR: begin
                    instr <= readData;
                    state <= FETCH_REGS;
                end
                FETCH_REGS: begin 
                    rs1 <= rs1Id == 0 ? 32'd0 : cpuRegisters[rs1Id];
                    rs2 <= rs2Id == 0 ? 32'd0 : cpuRegisters[rs2Id];
                    state <= EXECUTE; 
                end 
                EXECUTE: begin
                    if (isLoadInstr) begin
                        state <= LOAD;
                    end else if (isStoreInstr) begin
                        state <= STORE;
                    end else if (!isDivideInstr || divDone) begin
                        if (!isSystemInstr)
                            pc <= nextPc;
                        state <= FETCH_INSTR;
                    end
                end 
                LOAD: begin
                    state <= WAIT_DATA;
                end
                WAIT_DATA, STORE: begin
                    pc <= pc + 32'd4;
                    state <= FETCH_INSTR;
                end
                default: state <= FETCH_INSTR;
            endcase
        end
    end 


endmodule
