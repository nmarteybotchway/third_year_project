module memory (
    input  logic clk,
    input  logic [31:0] address_to_read,
    output logic [31:0] read_data,
    input  logic read_mem
);
    logic [31:0] MEM [0:255];

    always_ff @(posedge clk) begin
        // The 256-word memory covers the first 1024 bytes.
        if (read_mem)
            read_data <= (address_to_read[31:10] == 0)
                         ? MEM[address_to_read[9:2]] : 32'd0;
    end
endmodule
