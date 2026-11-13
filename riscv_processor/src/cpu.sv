`include "clock.sv"

module CPU (
    input CLK, 
    input RESET, 
    input RXD, 
    output TXD
); 
    wire clk; 
    wire resetn; 
    
    reg [31:0] MEM [0:255]; 
    reg [31:0] PC; 
    reg [31:0] instr; 
    
    typedef enum logic [3:0] {
        INST_ALUREG, 
        INST_ALUIMM, 
        INST_BRANCH, 
        INST_JALR, 
        INST_JAL,
        INST_AUIPC, 
        INST_LUT, 
        INST_LOAD, 
        INST_STORE, 
        INST_SYSTEM, 
        INST_BEQ, 
        INST_BNE, 
        INST_BLT, 
        INST_BGE, 
        INST_BLTU, 
        INST
        INST_ILLEGAL
    } opcode_enum; 

    opcode_enum opcode; 

    always_comb begin
        case(instr[6:0])
        7'b0110011: opcode = INST_ALUREG;
        7'b0010011: opcode = INST_ALUIMM;
        7'b1100011: opcode = INST_BRANCH;
        7'b1100111: opcode = INST_JALR;
        7'b1101111: opcode = INST_JAL;
        7'b0010111: opcode = INST_AUIPC;
        7'b0110111: opcode = INST_LUI;
        7'b0000011: opcode = INST_LOAD;
        7'b0100011: opcode = INST_STORE;
        7'b1110011: opcode = INST_SYSTEM;
        default:    opcode = INST_ILLEGAL;
        endcase

endmodule