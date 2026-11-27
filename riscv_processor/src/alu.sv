module alu (
    import alu_pkg::*;
    input  logic [31:0] operandA,
    input  logic [31:0] operandB,
    input  alu_operator aluOp,
    input  logic [2:0] funct3,
    input  logic [6:0] funct7,
    input  logic [4:0] shiftAmount,
    input logic isALUReg, 
    output logic  [31:0] shiftOutput
);
    // shifting...

    // by default the shifter is 
    // determine if we are dealing with a left shift
    logic shiftLeft;
    assign shiftLeft = (funct3 == 3'b001);
    // determine if we are dealing with arithmetic right shift (preserving sign)
    logic shiftRightArith;
    assign shiftRightArith = (funct3 == 3'b101) && funct7[5];

    // we reverse the input bits if performing a left shift. 
    // reversing and then performing a right shift, then reversing it again 
    // is the same as a left shift. 
    logic [31:0] shiftInput;
    assign shiftInput = shiftLeft ? {<<{operandA}} : operandA;
    logic [31:0] reversedOutput; 

    // in case we are dealing with right arithmetic shift, we preserve the sign
    // otherwise the extra bit that gets added will always be 0
    logic signed [32:0] extendedInput;
    assign extendedInput = {shiftRightArith & shiftInput[31], shiftInput};

    // carry out the actual right shift. 
    logic [31:0] shiftResult;
    assign shiftResult = 32'(extendedInput >>> shiftAmount);
    assign shiftOutput = shiftLeft ? {<<{shiftResult}} : shiftResult;

    // addition/subtraction 
    logic performSubtract = (aluOp == ALU_SUB) || 
                            (aluOp == ALU_SLT) || 
                            (aluOp == ALU_SLTU);
    //convert to two's complement depending on whether we are subtracting or not
    logic [31:0] operandBTwosComplement = 
        operandB ^ {32{performSubtract}};
    
    // 33-bits as we need to preserve carry for unsigned comparisons
    logic [32:0] additiveResult = {1'b0, operandA} + 
                                  {1'b0, operandBTwosComplement} + 
                                  {performSubtract}; 
    logic [31:0] result = additiveResult[31:0]; 
    logic carry = additiveResult[32]; 

    // unsigned less than - it is the negation of carry. If 
    // A >= B, there is no borrow, otherwise a borrow is required. 
    logic unsignedLessThan = ~carry; 


    assign signedLT = (operandA[31] ^ operandB[31])
                    ? operandA[31]
                    : arithmeticOutput[31];
endmodule
