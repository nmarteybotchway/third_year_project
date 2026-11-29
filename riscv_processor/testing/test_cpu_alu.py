import cocotb

from test_frontend import reset_cpu, step


def register_instruction(funct3, funct7=0, *, rd=5, rs1=1, rs2=2):
    """Encode a register-register instruction from its function and register fields."""
    return (funct7 << 25 | rs2 << 20 | rs1 << 15 |
            funct3 << 12 | rd << 7 | 0x33)


def immediate_instruction(funct3, immediate, *, rd=5, rs1=1):
    """Encode an ALU-immediate instruction with a 12-bit immediate."""
    return ((immediate & 0xFFF) << 20 | rs1 << 15 |
            funct3 << 12 | rd << 7 | 0x13)


def load_program(cpu, *instructions):
    """Load instruction words into memory starting at byte address zero."""
    for address, instruction in enumerate(instructions):
        cpu.MEM[address].value = instruction


async def execute_instruction(dut):
    """Step an instruction that completes in one execute cycle through all three stages."""
    for _ in range(3):  # Fetch, register read, and execute/writeback.
        await step(dut)


def expect_register(cpu, index, expected, instruction):
    """Check the contents of a register and identify the instruction on failure."""
    actual = int(cpu.cpuRegisters[index].value)
    assert actual == expected, (
        f"{instruction}: expected x{index}=0x{expected:08X}, got 0x{actual:08X}"
    )


@cocotb.test()
async def test_register_and_immediate_operands(dut):
    """Check that ADD reads a register and ADDI uses the encoded immediate."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 7
    cpu.cpuRegisters[2].value = 2
    load_program(cpu, register_instruction(0), immediate_instruction(0, -1, rd=6))

    await execute_instruction(dut)
    expect_register(cpu, 5, 9, "ADD")
    await execute_instruction(dut)
    expect_register(cpu, 6, 6, "ADDI")


@cocotb.test()
async def test_dependent_writeback(dut):
    """Check zero writeback and that later instructions read an earlier result."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 11
    cpu.cpuRegisters[2].value = 99
    load_program(cpu,
                 immediate_instruction(0, 7, rd=1, rs1=0),
                 register_instruction(0, 0x20, rd=2, rs2=1),
                 immediate_instruction(0, 1, rd=3))
    await execute_instruction(dut)
    expect_register(cpu, 1, 7, "ADDI")
    await execute_instruction(dut)
    expect_register(cpu, 2, 0, "SUB")
    # SUB would also produce zero using an old x1. Check a dependent result
    # that distinguishes the old and new values.
    await execute_instruction(dut)
    expect_register(cpu, 3, 8, "dependent ADDI")


@cocotb.test()
async def test_x0_reads(dut):
    """Check that both read ports return zero for x0 even if its backing slot is nonzero."""
    cpu = await reset_cpu(dut)
    # Poison the backing slot to verify both read ports supply architectural zero.
    cpu.cpuRegisters[0].value = 99
    cpu.cpuRegisters[1].value = 7
    load_program(cpu,
                 register_instruction(0, rs1=0, rs2=1),
                 register_instruction(0, rd=6, rs2=0))
    await execute_instruction(dut)
    expect_register(cpu, 5, 7, "ADD with rs1=x0")
    await execute_instruction(dut)
    expect_register(cpu, 6, 7, "ADD with rs2=x0")


@cocotb.test()
async def test_x0_discards_writes(dut):
    """Check that an instruction targeting x0 leaves its backing slot alone."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[0].value = 99
    load_program(cpu, immediate_instruction(0, 123, rd=0, rs1=0))
    await execute_instruction(dut)
    expect_register(cpu, 0, 99, "ADDI with rd=x0 must leave the backing slot alone")


@cocotb.test()
async def test_unsupported_encodings_leave_destination_unchanged(dut):
    """Check that reserved instruction encodings leave the destination unchanged."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 7
    cpu.cpuRegisters[2].value = 2
    cpu.cpuRegisters[5].value = 0xCAFEBABE
    load_program(cpu, register_instruction(0, 2),
                 immediate_instruction(1, 0x23),
                 immediate_instruction(5, 0x423))
    for name in ("reserved register encoding", "reserved SLLI encoding",
                 "reserved right-shift encoding"):
        await execute_instruction(dut)
        expect_register(cpu, 5, 0xCAFEBABE, name)


@cocotb.test()
async def test_multiply_writeback(dut):
    """Check the low and high product results for all four multiply instructions."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 0xFFFFFFFD
    cpu.cpuRegisters[2].value = 0x80000002
    cases = [
        ("MUL", 0, 0x7FFFFFFA),
        ("MULH", 1, 0x00000001),
        ("MULHSU", 2, 0xFFFFFFFE),
        ("MULHU", 3, 0x80000000),
    ]
    load_program(cpu, *(register_instruction(funct3, 1) for _, funct3, _ in cases))
    for name, _, expected in cases:
        await execute_instruction(dut)
        expect_register(cpu, 5, expected, name)


@cocotb.test()
async def test_addi_immediate_boundaries(dut):
    """Check ADDI at both immediate limits and across signed overflow."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 0x7FFFFFFF
    cases = [
        (0, 0x7FFFFFFF),
        (-2048, 0x7FFFF7FF),
        (2047, 0x800007FE),
        (1, 0x80000000),
    ]
    load_program(cpu, *(immediate_instruction(0, immediate) for immediate, _ in cases))
    for immediate, expected in cases:
        await execute_instruction(dut)
        expect_register(cpu, 5, expected, f"ADDI with immediate {immediate}")


@cocotb.test()
async def test_all_alu_instruction_encodings(dut):
    """Execute every base ALU encoding and check its destination register."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 0x80000001
    cpu.cpuRegisters[2].value = 0x103
    register_cases = [
        ("ADD", 0, 0, 0x80000104), ("SUB", 0, 0x20, 0x7FFFFEFE),
        ("SLL", 1, 0, 8), ("SLT", 2, 0, 1), ("SLTU", 3, 0, 0),
        ("XOR", 4, 0, 0x80000102), ("SRL", 5, 0, 0x10000000),
        ("SRA", 5, 0x20, 0xF0000000), ("OR", 6, 0, 0x80000103),
        ("AND", 7, 0, 1),
    ]
    immediate_cases = [
        ("ADDI", 0, -1, 0x80000000), ("SLLI", 1, 31, 0x80000000),
        ("SLTI", 2, -1, 1), ("SLTIU", 3, -1, 1),
        ("XORI", 4, -1, 0x7FFFFFFE), ("SRLI", 5, 3, 0x10000000),
        ("SRAI", 5, 0x403, 0xF0000000), ("ORI", 6, -1, 0xFFFFFFFF),
        ("ANDI", 7, 0, 0),
    ]
    cases = [
        (name, register_instruction(funct3, funct7), expected)
        for name, funct3, funct7, expected in register_cases
    ] + [
        (name, immediate_instruction(funct3, immediate), expected)
        for name, funct3, immediate, expected in immediate_cases
    ]
    load_program(cpu, *(instruction for _, instruction, _ in cases))
    for name, _, expected in cases:
        # An omitted write must fail even if consecutive cases expect the same result.
        cpu.cpuRegisters[5].value = expected ^ 0xFFFFFFFF
        await execute_instruction(dut)
        expect_register(cpu, 5, expected, name)
