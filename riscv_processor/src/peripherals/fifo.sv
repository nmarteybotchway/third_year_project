module fifo #(
    parameter int FIFO_ADDRESS_WIDTH = 8,
    parameter int FIFO_SLOT_WIDTH = 8
)(
    input  logic clk,
    input  logic reset,
    input  logic write,
    input  logic read,
    input  logic [FIFO_SLOT_WIDTH-1:0] item,
    output logic [FIFO_SLOT_WIDTH-1:0] readItem,
    output logic [FIFO_ADDRESS_WIDTH-1:0] currentCapacity,
    output logic full,
    output logic empty,
    output logic overflow,
    output logic underflow
);
    logic [FIFO_ADDRESS_WIDTH-1:0] readAddress, writeAddress;
    logic [FIFO_ADDRESS_WIDTH-1:0] nextRead, nextWrite, doubleNextWrite;
    logic readAccepted, writeAccepted;
    logic [FIFO_SLOT_WIDTH-1:0] memory [0:(1 << FIFO_ADDRESS_WIDTH)-1];

    assign nextRead = readAddress + 1'b1;
    assign nextWrite = writeAddress + 1'b1;
    assign doubleNextWrite = nextWrite + 1'b1;

    // Leave one slot unused so matching pointers mean empty.
    assign readAccepted = read && !empty;
    assign writeAccepted = write && (!full || readAccepted);

    always_ff @(posedge clk) begin
        if (reset) begin
            readAddress <= '0;
            writeAddress <= '0;
            readItem <= '0;
            currentCapacity <= '0;
            full <= 1'b0;
            empty <= 1'b1;
            overflow <= 1'b0;
            underflow <= 1'b0;
        end else begin
            overflow <= write && !writeAccepted;
            underflow <= read && !readAccepted;

            if (readAccepted) begin
                readItem <= memory[readAddress];
                readAddress <= nextRead;
            end
            if (writeAccepted) begin
                memory[writeAddress] <= item;
                writeAddress <= nextWrite;
            end

            case ({writeAccepted, readAccepted})
                2'b01: begin
                    full <= 1'b0;
                    empty <= (nextRead == writeAddress);
                    currentCapacity <= currentCapacity - 1'b1;
                end
                2'b10: begin
                    full <= (doubleNextWrite == readAddress);
                    empty <= 1'b0;
                    currentCapacity <= currentCapacity + 1'b1;
                end
                default: begin end // Both accepted or neither accepted.
            endcase
        end
    end
endmodule
