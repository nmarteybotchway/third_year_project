import cocotb

from test_cpu_alu import (
    execute_instruction,
    expect_register,
    immediate_instruction,
    load_program,
)
from test_frontend import NOP, reset_cpu
from test_jumps import expect_pc

BEQ, BNE, BLT, BGE, BLTU, BGEU = 0b000, 0b001, 0b100, 0b101, 0b110, 0b111


def branch(funct3, offset, *, rs1=1, rs2=2):
    """Encode a branch with a signed byte offset."""
    assert -4096 <= offset <= 4094 and offset % 2 == 0
    immediate = offset & 0x1FFF
    return (
        ((immediate >> 12) & 1) << 31
        | ((immediate >> 5) & 0x3F) << 25
        | rs2 << 20
        | rs1 << 15
        | funct3 << 12
        | ((immediate >> 1) & 0xF) << 8
        | ((immediate >> 11) & 1) << 7
        | 0x63
    )


async def check_branch(dut, name, funct3, a, b, *, taken):
    """Run one branch and check its PC, register writeback, and selected path."""
    cpu = await reset_cpu(dut)
    label = f"{name} with x1=0x{a:08X}, x2=0x{b:08X}"
    cpu.cpuRegisters[1].value = a
    cpu.cpuRegisters[2].value = b
    # Offset 8 places the bit pattern for x8 in the rd field of other formats.
    cpu.cpuRegisters[8].value = 0xCAFEBABE
    cpu.cpuRegisters[5].value = 0
    load_program(
        cpu,
        NOP,                                      # 0x00
        branch(funct3, 8),                        # 0x04
        immediate_instruction(0, 1, rd=5, rs1=0),  # 0x08: fall-through
        immediate_instruction(0, 2, rd=5, rs1=0),  # 0x0C: taken
    )

    await execute_instruction(dut)
    await execute_instruction(dut)
    expect_pc(cpu, 12 if taken else 8, label)
    expect_register(cpu, 8, 0xCAFEBABE, f"{label}: branches do not write back")

    await execute_instruction(dut)
    expect_register(cpu, 5, 2 if taken else 1, f"{label}: selected path")


@cocotb.test()
async def test_beq(dut):
    """Check that BEQ takes the branch only when the operands are equal."""
    await check_branch(dut, "BEQ", BEQ, 0, 0, taken=True)
    await check_branch(dut, "BEQ", BEQ, 0, 1, taken=False)


@cocotb.test()
async def test_bne(dut):
    """Check that BNE takes the branch only when the operands differ."""
    await check_branch(dut, "BNE", BNE, 0, 1, taken=True)
    await check_branch(dut, "BNE", BNE, 0, 0, taken=False)


@cocotb.test()
async def test_blt(dut):
    """Check that BLT treats all-ones as negative and falls through on equality."""
    await check_branch(dut, "BLT", BLT, 0xFFFFFFFF, 1, taken=True)
    await check_branch(dut, "BLT", BLT, 1, 1, taken=False)


@cocotb.test()
async def test_bge(dut):
    """Check that BGE includes equality and compares operands as signed."""
    await check_branch(dut, "BGE", BGE, 0x80000000, 0x80000000, taken=True)
    await check_branch(dut, "BGE", BGE, 0xFFFFFFFF, 1, taken=False)


@cocotb.test()
async def test_bltu(dut):
    """Check that BLTU treats all-ones as the largest unsigned value."""
    await check_branch(dut, "BLTU", BLTU, 1, 0xFFFFFFFF, taken=True)
    await check_branch(dut, "BLTU", BLTU, 0xFFFFFFFF, 1, taken=False)


@cocotb.test()
async def test_bgeu(dut):
    """Check that BGEU compares operands as unsigned and includes equality."""
    await check_branch(dut, "BGEU", BGEU, 0xFFFFFFFF, 1, taken=True)
    await check_branch(dut, "BGEU", BGEU, 1, 0xFFFFFFFF, taken=False)
    await check_branch(dut, "BGEU", BGEU, 0xFFFFFFFF, 0xFFFFFFFF, taken=True)


@cocotb.test()
async def test_backward_branch_loop(dut):
    """Check a negative offset by taking a loop branch once and then exiting."""
    cpu = await reset_cpu(dut)
    load_program(
        cpu,
        immediate_instruction(0, 2, rd=1, rs1=0),   # 0x00: initialize counter
        immediate_instruction(0, -1, rd=1, rs1=1),  # 0x04: decrement
        branch(BNE, -4, rs1=1, rs2=0),              # 0x08: loop while nonzero
        immediate_instruction(0, 7, rd=5, rs1=0),  # 0x0C: after loop
    )

    for _ in range(3):
        await execute_instruction(dut)
    expect_register(cpu, 1, 1, "First loop iteration")
    expect_pc(cpu, 4, "Taken backward BNE")

    await execute_instruction(dut)
    await execute_instruction(dut)
    expect_register(cpu, 1, 0, "Second loop iteration")
    expect_pc(cpu, 12, "Untaken backward BNE")
    await execute_instruction(dut)
    expect_register(cpu, 5, 7, "Instruction after the loop")


@cocotb.test()
async def test_zero_offset_branch(dut):
    """Check that a taken branch with a zero offset returns to itself."""
    cpu = await reset_cpu(dut)
    load_program(cpu, NOP, branch(BEQ, 0, rs1=0, rs2=0))
    await execute_instruction(dut)
    await execute_instruction(dut)
    expect_pc(cpu, 4, "Taken BEQ with zero offset")


@cocotb.test()
async def test_reserved_branch_encodings_fall_through(dut):
    """Check that neither reserved funct3 encoding takes a branch."""
    cpu = await reset_cpu(dut)
    load_program(cpu, branch(0b010, 8), branch(0b011, 8))
    for expected_pc in (4, 8):
        await execute_instruction(dut)
        expect_pc(cpu, expected_pc, "Reserved branch encoding")
