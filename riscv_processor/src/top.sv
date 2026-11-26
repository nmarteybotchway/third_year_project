module top (
    input  wire CLK,
    input  wire RESET_N
);
    // Assert reset at configuration and on a button press.
    // Release it synchronously after two clock edges.
    reg [1:0] reset_pipe = 2'b11;
    always @(posedge CLK or negedge RESET_N) begin
        if (!RESET_N)
            reset_pipe <= 2'b11;
        else
            reset_pipe <= {reset_pipe[0], 1'b0};
    end

    CPU cpu (
        .CLK(CLK),
        .RESET(reset_pipe[1]),
        .RXD(1'b1),
        .TXD()
    );
endmodule
