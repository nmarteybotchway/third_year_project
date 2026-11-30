module memory (
    input  logic clk,
    input  logic [31:0] addressToRead,
    output logic [31:0] readData,
    input  logic readMem,
    input  logic [31:0] dataToWrite,
    input  logic [3:0] byteToWriteMask
);
    logic [31:0] mem [0:255];

    // The single address port is shared by reads and writes.
    logic [7:0] wordAddress;
    logic addressInRange;
    assign wordAddress = addressToRead[9:2];
    assign addressInRange = addressToRead[31:10] == 0;

    always_ff @(posedge clk) begin
        if (readMem)
            readData <= addressInRange ? mem[wordAddress] : 32'd0;

        for (int byteLane = 0; byteLane < 4; byteLane++) begin
            if (addressInRange && byteToWriteMask[byteLane])
                mem[wordAddress][8 * byteLane +: 8] <= dataToWrite[8 * byteLane +: 8];
        end
    end
endmodule
