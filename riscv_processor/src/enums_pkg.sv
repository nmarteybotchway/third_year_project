package enums_pkg;
  typedef enum logic [3:0] {
    ALU_ADD, 
    ALU_SUB, 
    ALU_SLL, 
    ALU_SLT, 
    ALU_SLTU, 
    ALU_XOR, 
    ALU_SRL, 
    ALU_SRA, 
    ALU_OR, 
    ALU_AND
  } alu_operator;

  typedef enum logic [2:0] {
    MUL, 
    MULH, 
    MULHSU, 
    MULHU
  } multiplier_operator;

  typedef enum logic [2:0] {
    DIV, 
    DIVU, 
    REM, 
    REMU
  } division_operator;

    typedef enum logic [2:0] {
        IDLE,
        PREPARE_A,
        PREPARE_B,
        DIVIDE,
        FINISH
    } division_state;
endpackage