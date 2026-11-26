`include "clock.sv"

module CPU (
    input CLK, 
    input RESET, 
    input RXD, 
    output TXD
); 
    wire clk; 
    wire reset; 
    
    reg [31:0] MEM [0:255]; 
    reg [31:0] PC; 
    reg [31:0] instr; 
    
    wire isALURegInstr  =  (instr[6:0] == 7'b0110011);
    wire isALUImmInstr =  (instr[6:0] == 7'b0010011);
    wire isBranchInstr  =  (instr[6:0] == 7'b1100011);
    wire isJALRInstr    =  (instr[6:0] == 7'b1100111);
    wire isJALInstr     =  (instr[6:0] == 7'b1101111);
    wire isAUIPCInstr   =  (instr[6:0] == 7'b0010111);
    wire isLUIInstr     =  (instr[6:0] == 7'b0110111);
    wire isLoadInstr    =  (instr[6:0] == 7'b0000011);
    wire isStoreInstr   =  (instr[6:0] == 7'b0100011); 
    wire isSYSTEMInstr  =  (instr[6:0] == 7'b1110011); 

    wire [31:0] Uimm={instr[31], instr[30:12], {12{1'b0}}};
    wire [31:0] Iimm={{21{instr[31]}}, instr[30:20]};
    wire [31:0] Simm={{21{instr[31]}}, instr[30:25],instr[11:7]};
    wire [31:0] Bimm={{20{instr[31]}}, instr[7],instr[30:25],instr[11:8],1'b0};
    wire [31:0] Jimm={{12{instr[31]}}, instr[19:12],instr[20],instr[30:21],1'b0};

    // setting up the registers we use for instructions
    wire [4:0] rs1Id = instr[19:15];
    wire [4:0] rs2Id = instr[24:20];
    wire [4:0] rdId  = instr[11:7];
    wire [31:0] rs1; 
    wire [31:0] rs2; 


    wire [2:0] funct3 = instr[14:12]; 
    wire [6:0] funct7 = instr[31:25];

    // setting up the registers for the CPU 
    reg [31:0] cpuRegisters [0:31]; 

    // writeback register and signal indicating whether we should write back 
    wire [31:0] writeBackData;
    wire shouldWriteBack; // 0 if we shouldn't write back, 1 if we should. 
    assign writeBackData = 0; 
    assign writeBackData = 0; 


    localparam [31:0] NOP = 32'h00000013;

    localparam FETCH_INSTR = 0; 
    localparam FETCH_REGS = 1; 
    localparam EXECUTE = 2; 
    reg [1:0] state = FETCH_INSTR; 

    always @(posedge clk) begin 
        if(reset) begin 
            PC <= 0; 
            state <= FETCH_INSTR; 
            instr <= NOP; 
        end else begin 
            // in the case we need to write back data
            // and register we want to write data back to isn't x0
            // then store the data in that register.
            if (writeBackData && rdId != 0) begin 
                cpuRegisters[rdId] <= writeBackData; 
            end 

            case(state) 
                FETCH_INSTR: begin 
                    instr <= MEM[PC]; 
                    state <= FETCH_REGS; 
                end 
                FETCH_REGS: begin 
                    rs1 <= cpuRegisters[rs1Id]; 
                    rs2 <= cpuRegister[rs2Id]; 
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