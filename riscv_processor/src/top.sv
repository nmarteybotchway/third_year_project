module top (
    input  logic clk,
    input  logic resetN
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

    logic [31:0] addressToRead, readData;
    logic readMem;

    memory instructionMemory (
        .clk(clk),
        .addressToRead(addressToRead),
        .readData(readData),
        .readMem(readMem),
        .dataToWrite(32'd0),
        .byteToWriteMask(4'b0000)
    );

    CPU cpu (
        .clk(clk),
        .reset(resetSync[1]),
        .rxd(1'b1),
        .txd(),
        .addressToRead(addressToRead),
        .readMem(readMem),
        .readData(readData)
    );
endmodule
