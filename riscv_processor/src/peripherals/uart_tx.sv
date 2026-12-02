
module uart_tx #(
    parameter int unsigned CLK_FREQ,
    parameter int unsigned BAUD_RATE
)(
    input  logic       clock,
    input  logic       reset,

    input  logic [7:0] uartTxByte,
    input  logic       uartTxDataValid,
    output logic       uartTxReady,

    output logic       uartTxSerial
);

    localparam CLKS_PER_BIT =
        (CLK_FREQ + BAUD_RATE / 2) / BAUD_RATE;

    localparam COUNTER_WIDTH =
        (CLKS_PER_BIT > 1) ? $clog2(CLKS_PER_BIT) : 1;

    typedef enum logic {
        IDLE,
        TRANSMIT
    } txState;

    txState state;

    logic [COUNTER_WIDTH-1:0] clockCount;
    logic [3:0] bitIndex;
    logic [9:0] txShiftReg;

    logic bitTick;

    assign bitTick =
        clockCount == COUNTER_WIDTH'(CLKS_PER_BIT - 1);

    assign uartTxReady = (state == IDLE);

    assign uartTxSerial = txShiftReg[0];

    // Timing circuitry.
    always_ff @(posedge clock) begin
        if (reset || state == IDLE || bitTick)
            clockCount <= '0;
        else
            clockCount <= clockCount + 1'b1;
    end

    // Transmitter state machine.
    always_ff @(posedge clock) begin
        if (reset) begin
            state      <= IDLE;
            bitIndex   <= '0;
            txShiftReg <= '1;
        end else begin
            case (state)

                IDLE: begin
                    bitIndex <= '0;

                    if (uartTxDataValid && uartTxReady) begin
                        // Construct complete 8N1 frame.
                        txShiftReg <= {
                            1'b1,
                            uartTxByte,
                            1'b0
                        };

                        state <= TRANSMIT;
                    end
                end

                TRANSMIT: begin
                    if (bitTick) begin

                        // Expose the next bit.
                        txShiftReg <= {
                            1'b1,
                            txShiftReg[9:1]
                        };

                        if (bitIndex == 4'd9) begin
                            state <= IDLE;
                        end else begin
                            bitIndex <= bitIndex + 1'b1;
                        end
                    end
                end

                default: begin
                    state      <= IDLE;
                    txShiftReg <= '1;
                end

            endcase
        end
    end

endmodule
