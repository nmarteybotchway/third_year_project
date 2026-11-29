module divider (
    input  logic clk,
    input  logic reset,
    input  logic start,
    input  logic [31:0] operandA,
    input  logic [31:0] operandB,
    input  enums_pkg::division_operator divOp,

    // The shared ALU subtracts aluOperandB from aluOperandA.
    // A carry-out of one means the subtraction did not borrow.
    output logic [31:0] aluOperandA,
    output logic [31:0] aluOperandB,
    input  logic [31:0] difference,
    input  logic carry,

    output logic [31:0] result,
    output logic busy,
    output logic done
);
    import enums_pkg::*;

    // Restoring division processes one dividend bit per cycle.
    division_state state;
    logic [31:0] remainder, quotient, divisor;
    logic [31:0] shiftedRemainder, unsignedResult;
    logic [4:0] iteration;

    logic negateA, negateB, negateResult;
    logic isRemainder, isSignedOperation;

    assign busy = (state != IDLE);
    assign isSignedOperation = (divOp == DIV) || (divOp == REM);
    assign shiftedRemainder = {remainder[30:0], quotient[31]};
    assign unsignedResult = isRemainder ? remainder : quotient;

    always_comb begin
        aluOperandA = 32'd0;
        aluOperandB = 32'd0;

        case (state)
            PREPARE_A: aluOperandB = quotient;
            PREPARE_B: aluOperandB = divisor;
            DIVIDE: begin
                aluOperandA = shiftedRemainder;
                aluOperandB = divisor;
            end
            FINISH: aluOperandB = unsignedResult;
            default: begin end
        endcase
    end

    always_ff @(posedge clk) begin
        if (reset) begin
            state <= IDLE;
            remainder <= 32'd0;
            quotient <= 32'd0;
            divisor <= 32'd0;
            iteration <= 5'd0;
            negateA <= 1'b0;
            negateB <= 1'b0;
            negateResult <= 1'b0;
            isRemainder <= 1'b0;
            result <= 32'd0;
            done <= 1'b0;
        end else begin
            done <= 1'b0;
            case (state)
                IDLE: begin
                    if (start) begin
                        quotient <= operandA;
                        divisor <= operandB;
                        remainder <= 32'd0;
                        iteration <= 5'd0;
                        negateA <= isSignedOperation && operandA[31];
                        negateB <= isSignedOperation && operandB[31];
                        isRemainder <= (divOp == REM) || (divOp == REMU);
                        // A zero divisor produces an all-ones quotient.
                        negateResult <= ((divOp == REM) && operandA[31]) ||
                                        ((divOp == DIV) && (operandA[31] ^ operandB[31]) &&
                                         (operandB != 32'd0));
                        state <= PREPARE_A;
                    end
                end
                PREPARE_A: begin
                    if (negateA)
                        quotient <= difference;
                    state <= PREPARE_B;
                end
                PREPARE_B: begin
                    if (negateB)
                        divisor <= difference;
                    state <= DIVIDE;
                end
                DIVIDE: begin
                    // Keep the shifted remainder when the trial subtraction borrows.
                    remainder <= carry ? difference : shiftedRemainder;
                    quotient <= {quotient[30:0], carry};
                    if (iteration == 5'd31)
                        state <= FINISH;
                    else
                        iteration <= iteration + 1'b1;
                end
                FINISH: begin
                    result <= negateResult ? difference : unsignedResult;
                    done <= 1'b1;
                    state <= IDLE;
                end
                default: state <= IDLE;
            endcase
        end
    end
endmodule
