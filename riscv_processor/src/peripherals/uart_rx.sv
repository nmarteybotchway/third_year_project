
module uart_rx #(
    parameter int unsigned CLK_FREQ,
    parameter int unsigned BAUD_RATE
)(
    input  logic       clock,
    input  logic       reset,
    input  logic       uartRxSerial,

    output logic       uartRxDataValid,
    output logic [7:0] uartRxByte,
    output logic       framingError
);

    localparam CLKS_PER_BIT =
        (CLK_FREQ + BAUD_RATE / 2) / BAUD_RATE;

    localparam COUNTER_WIDTH =
        (CLKS_PER_BIT > 1) ? $clog2(CLKS_PER_BIT) : 1;

    localparam logic [COUNTER_WIDTH-1:0] HALF_BIT_LIMIT =
        COUNTER_WIDTH'((CLKS_PER_BIT - 1) / 2);

    localparam logic [COUNTER_WIDTH-1:0] FULL_BIT_LIMIT =
        COUNTER_WIDTH'(CLKS_PER_BIT - 1);

    typedef enum logic [1:0] {
        IDLE,
        RX_START_BIT,
        RX_DATA_BITS,
        RX_STOP_BIT
    } rxState;

    rxState state;

    logic rxDataRegTmp;
    logic rxDataReg;

    logic [COUNTER_WIDTH-1:0] clockCount;
    logic [COUNTER_WIDTH-1:0] timingLimit;

    logic sampleTick;

    logic [2:0] bitIndex;
    logic [7:0] rxShiftReg;

    // Select half-bit or full-bit sampling interval.
    assign timingLimit = (state == RX_START_BIT)
        ? HALF_BIT_LIMIT
        : FULL_BIT_LIMIT;

    assign sampleTick = (clockCount == timingLimit);

    // Two-flip-flop synchroniser.
    always_ff @(posedge clock) begin
        if (reset) begin
            rxDataRegTmp <= 1'b1;
            rxDataReg    <= 1'b1;
        end else begin
            rxDataRegTmp <= uartRxSerial;
            rxDataReg    <= rxDataRegTmp;
        end
    end

    // Shared timing circuitry.
    always_ff @(posedge clock) begin
        if (reset || state == IDLE || sampleTick)
            clockCount <= '0;
        else
            clockCount <= clockCount + 1'b1;
    end

    // UART receiver control logic.
    always_ff @(posedge clock) begin
        if (reset) begin
            state           <= IDLE;
            bitIndex        <= '0;
            rxShiftReg      <= '0;
            uartRxByte      <= '0;
            uartRxDataValid <= 1'b0;
            framingError    <= 1'b0;
        end else begin

            // Single-cycle output pulses.
            uartRxDataValid <= 1'b0;
            framingError    <= 1'b0;

            case (state)

                IDLE: begin
                    bitIndex <= '0;

                    if (!rxDataReg)
                        state <= RX_START_BIT;
                end

                RX_START_BIT: begin
                    if (sampleTick) begin
                        if (!rxDataReg)
                            state <= RX_DATA_BITS;
                        else
                            state <= IDLE;
                    end
                end

                RX_DATA_BITS: begin
                    if (sampleTick) begin

                        rxShiftReg <= {
                            rxDataReg,
                            rxShiftReg[7:1]
                        };

                        if (bitIndex == 3'd7)
                            state <= RX_STOP_BIT;
                        else
                            bitIndex <= bitIndex + 1'b1;

                    end
                end

                RX_STOP_BIT: begin
                    if (sampleTick) begin

                        if (rxDataReg) begin
                            uartRxByte      <= rxShiftReg;
                            uartRxDataValid <= 1'b1;
                        end else begin
                            framingError <= 1'b1;
                        end

                        state <= IDLE;

                    end
                end

                default: state <= IDLE;

            endcase
        end
    end

endmodule
