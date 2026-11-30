module load_store_unit (
    input  logic [31:0] address,
    input  logic [31:0] memReadData,
    input  logic [2:0]  funct3,

    output logic [31:0] loadData
);
    logic [15:0] loadHalfword;
    logic [7:0] loadByte;
    logic memoryAccessByte, memoryAccessHalfWord, loadSign;

    assign loadHalfword = address[1] ? memReadData[31:16] : memReadData[15:0];
    assign loadByte = address[0] ? loadHalfword[15:8] : loadHalfword[7:0];

    assign memoryAccessByte = funct3[1:0] == 2'b00;
    assign memoryAccessHalfWord = funct3[1:0] == 2'b01;
    assign loadSign = !funct3[2] & (memoryAccessByte ? loadByte[7] : loadHalfword[15]);

    assign loadData = memoryAccessByte ? {{24{loadSign}}, loadByte} : 
                    memoryAccessHalfWord ? {{16{loadSign}}, loadHalfword} : 
                    memReadData;
    
endmodule
