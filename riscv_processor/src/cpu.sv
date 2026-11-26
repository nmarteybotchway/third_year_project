module CPU (
    input  wire CLK,
    input  wire RESET,
    output wire program_pass
);
    localparam [1:0] FETCH_INSTR = 2'd0;
    localparam [1:0] FETCH_REGS  = 2'd1;
    localparam [1:0] EXECUTE     = 2'd2;
    localparam [1:0] HALT        = 2'd3;

    localparam [31:0] EBREAK = 32'h0010_0073;

    reg [1:0] state;
    reg [31:0] PC;
    reg [31:0] instr;
    reg [31:0] rs1;
    reg [31:0] cpuRegisters [0:31];

    wire [4:0] rs1Id = instr[19:15];
    wire [4:0] rdId = instr[11:7];
    wire [31:0] immediate = {{20{instr[31]}}, instr[31:20]};
    wire isAddi = instr[6:0] == 7'b0010011 && instr[14:12] == 3'b000;

    // In this smoke test, EBREAK at byte address 8 marks completion.
    assign program_pass = state == HALT && PC == 32'd8 &&
                          instr == EBREAK && cpuRegisters[1] == 32'd42;

    always @(posedge CLK) begin
        if (RESET) begin
            PC <= 32'd0;
            state <= FETCH_INSTR;
        end else begin
            case (state)
                FETCH_INSTR: begin
                    // Small instruction ROM embedded in the bitstream.
                    case (PC)
                        32'd0: instr <= 32'h0070_0093; // addi x1, x0, 7
                        32'd4: instr <= 32'h0230_8093; // addi x1, x1, 35
                        default: instr <= EBREAK;
                    endcase
                    state <= FETCH_REGS;
                end
                FETCH_REGS: begin
                    rs1 <= rs1Id == 0 ? 32'd0 : cpuRegisters[rs1Id];
                    state <= EXECUTE;
                end
                EXECUTE: begin
                    if (isAddi) begin
                        if (rdId != 0)
                            cpuRegisters[rdId] <= rs1 + immediate;
                        PC <= PC + 32'd4;
                        state <= FETCH_INSTR;
                    end else begin
                        state <= HALT;
                    end
                end
                HALT: begin
                    // Wait for reset.
                end
                default: state <= HALT;
            endcase
        end
    end
endmodule
