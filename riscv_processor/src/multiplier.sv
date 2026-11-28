module multiplier (
    input  logic [31:0] operandA,
    input  logic [31:0] operandB,
    input  enums_pkg::multiplier_operator mulOp,
    output logic [31:0] result
);
    import enums_pkg::*;

    logic signedBitOpA;
    logic signedBitOpB;
    logic signed [32:0] signedMultiplier;
    logic signed [32:0] signedMultiplicand;
    logic signed [63:0] product;

    assign signedBitOpA = operandA[31] & ((mulOp == MULH) || (mulOp == MULHSU));
    assign signedBitOpB = operandB[31] & (mulOp == MULH);

    assign signedMultiplier = {signedBitOpA, operandA};
    assign signedMultiplicand = {signedBitOpB, operandB};
    assign product = signedMultiplier * signedMultiplicand;

    assign result = (mulOp == MUL) ? product[31:0] : product[63:32];

endmodule
