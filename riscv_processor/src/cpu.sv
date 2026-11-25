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
    
    wire isALUReg  =  (instr[6:0] == 7'b0110011);
    wire isALUImm =  (instr[6:0] == 7'b0010011);
    wire isBranch  =  (instr[6:0] == 7'b1100011);
    wire isJALR    =  (instr[6:0] == 7'b1100111);
    wire isJAL     =  (instr[6:0] == 7'b1101111);
    wire isAUIPC   =  (instr[6:0] == 7'b0010111);
    wire isLUI     =  (instr[6:0] == 7'b0110111);
    wire isLoad    =  (instr[6:0] == 7'b0000011);
    wire isStore   =  (instr[6:0] == 7'b0100011); 
    wire isSYSTEM  =  (instr[6:0] == 7'b1110011); 

    wire [31:0] Uimm={instr[31], instr[30:12], {12{1'b0}}};
    wire [31:0] Iimm={{21{instr[31]}}, instr[30:20]};
    wire [31:0] Simm={{21{instr[31]}}, instr[30:25],instr[11:7]};
    wire [31:0] Bimm={{20{instr[31]}}, instr[7],instr[30:25],instr[11:8],1'b0};
    wire [31:0] Jimm={{12{instr[31]}}, instr[19:12],instr[20],instr[30:21],1'b0};

    wire [4:0] rs1Id = instr[19:15];
    wire [4:0] rs2Id = instr[24:20];
    wire [4:0] rdId  = instr[11:7];

    wire [2:0] funct3 = instr[14:12]; 
    wire [6:0] funct7 = instr[31:25];


    localparam [31:0] NOP = 32'h00000013;
    always @(posedge clk) begin 
        if(reset) begin 
            PC <= 0; 
            instr <= NOP; 
        end else if (!isSYSTEM) begin 
            instr <= MEM[PC]; 
            PC <= PC + 1; 
        end 
    end 


endmodule