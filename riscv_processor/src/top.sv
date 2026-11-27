module top (
    input  logic CLK,
    input  logic RESET_N
);
    // Assert reset at configuration and on a button press.
    // Release it synchronously after two clock edges.
    logic [1:0] reset_sync = 2'b11;
    always_ff @(posedge CLK or negedge RESET_N) begin
        if (!RESET_N)
            reset_sync <= 2'b11;
        else
            reset_sync <= {reset_sync[0], 1'b0};
    end

    CPU cpu (
        .CLK(CLK),
        .RESET(reset_sync[1]),
        .RXD(1'b1),
        .TXD()
    );
endmodule
