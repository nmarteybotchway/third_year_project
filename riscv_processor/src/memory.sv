module memory #(
    parameter INIT_FILE = ""
) (
    input  logic clk,
    input  logic [31:0] addressToRead,
    output logic [31:0] readData,
    input  logic readMem,
    input  logic [31:0] dataToWrite,
    input  logic [3:0] byteToWriteMask
);
    // Match the 256 KiB layout starting at address zero in firmware/memory.ld.
    localparam int WORD_COUNT = 256 * 1024 / 4;
    localparam int WORD_ADDRESS_WIDTH = $clog2(WORD_COUNT);
    logic [31:0] mem [0:WORD_COUNT-1];

    if (INIT_FILE != "") begin : bootImage
        initial $readmemh(INIT_FILE, mem);
    end

    // The single address port is shared by reads and writes.
    logic [WORD_ADDRESS_WIDTH-1:0] wordAddress;
    logic addressInRange;
    assign wordAddress = addressToRead[WORD_ADDRESS_WIDTH+1:2];
    assign addressInRange = addressToRead[31:WORD_ADDRESS_WIDTH+2] == '0;

    always_ff @(posedge clk) begin
        if (readMem)
            readData <= addressInRange ? mem[wordAddress] : 32'd0;

        for (int byteLane = 0; byteLane < 4; byteLane++) begin
            if (addressInRange && byteToWriteMask[byteLane])
                mem[wordAddress][8 * byteLane +: 8] <= dataToWrite[8 * byteLane +: 8];
        end
    end
endmodule
