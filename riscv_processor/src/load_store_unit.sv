module load_store_unit (
    input  logic [31:0] address,
    input  logic [31:0] memReadData,
    input  logic [31:0] storeData,
    input  logic [2:0]  funct3,

    output logic [31:0] loadData,
    output logic [31:0] dataToWrite,
    output logic [3:0]  storeByteMask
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

    // Replicate the source value and let the mask select the destination lanes.
    always_comb begin
        dataToWrite = 32'd0;
        storeByteMask = 4'b0000;
        case (funct3)
            3'b000: begin // SB
                dataToWrite = {4{storeData[7:0]}};
                storeByteMask = 4'b0001 << address[1:0];
            end
            3'b001: begin // SH
                dataToWrite = {2{storeData[15:0]}};
                if (!address[0])
                    storeByteMask = address[1] ? 4'b1100 : 4'b0011;
            end
            3'b010: begin // SW
                dataToWrite = storeData;
                if (address[1:0] == 2'b00)
                    storeByteMask = 4'b1111;
            end
            default: begin end
        endcase
    end
endmodule
