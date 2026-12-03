module top #(
    parameter MEM_INIT_FILE = "firmware/build/program.hex"
) (
    input  logic clk,
    input  logic resetN,
    input  logic uartRx,
    output logic uartTx
);
    // Assert reset at configuration and on a button press.
    // Release it synchronously after two clock edges.
    logic [1:0] resetSync = 2'b11;
    always_ff @(posedge clk or negedge resetN) begin
        if (!resetN)
            resetSync <= 2'b11;
        else
            resetSync <= {resetSync[0], 1'b0};
    end

    logic [31:0] addressToRead, readData, dataToWrite;
    logic [3:0] byteToWriteMask;
    logic readMem;

    localparam logic [31:0] UART_TX_DATA = 32'h00040000;
    localparam logic [31:0] UART_RX_DATA = 32'h00040004;
    localparam logic [31:0] UART_STATUS  = 32'h00040008;

    typedef enum logic [1:0] {READ_RAM, READ_RX, READ_STATUS, READ_ZERO} readSource;
    readSource readResponse;
    logic [31:0] ramReadData, statusReadData;
    logic ramSelected, rxPop, txWrite, txReady;
    logic rxValid, rxEmpty, framingError, rxOverflow;
    logic framingErrorPending, rxOverflowPending;
    logic [7:0] rxByte, fifoReadByte;

    assign ramSelected = (addressToRead[31:18] == '0);
    assign rxPop = readMem && (addressToRead == UART_RX_DATA) && !rxEmpty;
    assign txWrite = (addressToRead == UART_TX_DATA) && byteToWriteMask[0];

    // Keep the response selection after the CPU releases its read request.
    always_ff @(posedge clk) begin
        if (resetSync[1]) begin
            readResponse <= READ_ZERO;
            statusReadData <= '0;
            framingErrorPending <= 1'b0;
            rxOverflowPending <= 1'b0;
        end else begin
            framingErrorPending <= framingErrorPending || framingError;
            rxOverflowPending <= rxOverflowPending || rxOverflow;
            if (readMem) begin
                if (ramSelected)
                    readResponse <= READ_RAM;
                else if (rxPop)
                    readResponse <= READ_RX;
                else if (addressToRead == UART_STATUS) begin
                    readResponse <= READ_STATUS;
                    statusReadData <= {28'd0, rxOverflowPending, framingErrorPending,
                                       !rxEmpty, txReady};
                end else
                    readResponse <= READ_ZERO;
            end
        end
    end

    always_comb begin
        case (readResponse)
            READ_RAM:    readData = ramReadData;
            READ_RX:     readData = {24'd0, fifoReadByte};
            READ_STATUS: readData = statusReadData;
            default:     readData = 32'd0;
        endcase
    end

    uart_tx #(.CLK_FREQ(50_000_000), .BAUD_RATE(115_200)) uartTransmitter (
        .clock(clk),
        .reset(resetSync[1]),
        .uartTxByte(dataToWrite[7:0]),
        .uartTxDataValid(txWrite),
        .uartTxReady(txReady),
        .uartTxSerial(uartTx)
    );

    uart_rx #(.CLK_FREQ(50_000_000), .BAUD_RATE(115_200)) uartReceiver (
        .clock(clk),
        .reset(resetSync[1]),
        .uartRxSerial(uartRx),
        .uartRxDataValid(rxValid),
        .uartRxByte(rxByte),
        .framingError(framingError)
    );

    fifo rxFifo (
        .clk(clk),
        .reset(resetSync[1]),
        .write(rxValid),
        .read(rxPop),
        .item(rxByte),
        .readItem(fifoReadByte),
        .currentCapacity(),
        .full(),
        .empty(rxEmpty),
        .overflow(rxOverflow),
        .underflow()
    );

    memory #(.INIT_FILE(MEM_INIT_FILE)) instructionMemory (
        .clk(clk),
        .addressToRead(addressToRead),
        .readData(ramReadData),
        .readMem(readMem && ramSelected),
        .dataToWrite(dataToWrite),
        .byteToWriteMask(ramSelected ? byteToWriteMask : 4'b0000)
    );

    CPU cpu (
        .clk(clk),
        .reset(resetSync[1]),
        .rxd(1'b1),
        .txd(),
        .addressToRead(addressToRead),
        .readMem(readMem),
        .readData(readData),
        .dataToWrite(dataToWrite),
        .byteToWriteMask(byteToWriteMask)
    );
endmodule
