module alu (
    input  logic [31:0] operandA,
    input  logic [31:0] operandB,
    input  enums_pkg::alu_operator aluOp,
    output logic [31:0] result,
    output logic carryOut
);
    import enums_pkg::*;

    // Shared shifter for left, logical right, and arithmetic right shifts.
    logic shiftLeft;
    logic shiftRightArith;
    logic [31:0] reversedOperandA, shiftInput, shiftResult, reversedShiftResult;
    logic signed [32:0] extendedInput;

    // Identify the shift direction and whether to preserve the sign.
    assign shiftLeft = aluOp == ALU_SLL;
    assign shiftRightArith = aluOp == ALU_SRA;

    // A left shift is equivalent to reversing the input bits, shifting right,
    // and reversing the result.
    assign reversedOperandA = {<<{operandA}};
    assign reversedShiftResult = {<<{shiftResult}};
    assign shiftInput = shiftLeft ? reversedOperandA : operandA;

    // Extend with the sign bit for arithmetic right shifts and zero otherwise.
    assign extendedInput = {shiftRightArith & shiftInput[31], shiftInput};
    // Use the low five bits of operand B as the shift amount.
    assign shiftResult = 32'(extendedInput >>> operandB[4:0]);

    // Shared adder for addition, subtraction, and comparisons.
    logic performSubtract;
    logic [31:0] adjustedOperandB;
    logic [32:0] additiveResult;
    logic signedLessThan, unsignedLessThan;

    assign performSubtract = (aluOp == ALU_SUB) ||
                             (aluOp == ALU_SLT) || (aluOp == ALU_SLTU);
    // For subtraction, invert operand B and add one to form its two's complement.
    assign adjustedOperandB = operandB ^ {32{performSubtract}};
    // Keep the carry-out in bit 32 for the unsigned comparison.
    assign additiveResult = {1'b0, operandA} + {1'b0, adjustedOperandB} +
                            {32'b0, performSubtract};
    assign carryOut = additiveResult[32];
    // An unsigned subtraction borrows when A is less than B, clearing carry-out.
    assign unsignedLessThan = ~carryOut;
    assign signedLessThan = (operandA[31] ^ operandB[31])
                            ? operandA[31] : additiveResult[31];

    always_comb begin
        case (aluOp)
            ALU_ADD, ALU_SUB: result = 32'(additiveResult);
            ALU_SLL:         result = reversedShiftResult;
            ALU_SRL, ALU_SRA: result = shiftResult;
            ALU_SLT:         result = {31'b0, signedLessThan};
            ALU_SLTU:        result = {31'b0, unsignedLessThan};
            ALU_XOR:         result = operandA ^ operandB;
            ALU_OR:          result = operandA | operandB;
            ALU_AND:         result = operandA & operandB;
            default:         result = 32'd0;
        endcase
    end
endmodule
