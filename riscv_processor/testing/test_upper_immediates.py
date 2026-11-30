import cocotb

from test_cpu_alu import (
    execute_instruction,
    expect_register,
    immediate_instruction,
    load_program,
)
from test_frontend import NOP, reset_cpu
from test_jumps import expect_pc

LUI = 0x37
AUIPC = 0x17


def upper_immediate_instruction(opcode, rd, immediate):
    """Encode a U-type instruction from its unshifted 20-bit immediate."""
    assert 0 <= immediate <= 0xFFFFF
    return (immediate << 12) | (rd << 7) | opcode


async def check_upper_immediate(dut, opcode, immediate, expected, label, *, rd=5):
    """Run a U-type instruction at byte address 8 and check writeback and PC."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[rd].value = 0xCAFEBABE
    load_program(cpu, NOP, NOP, upper_immediate_instruction(opcode, rd, immediate))

    await execute_instruction(dut)
    await execute_instruction(dut)
    expect_pc(cpu, 0x08, f"Before {label}")

    await execute_instruction(dut)
    expect_register(cpu, rd, expected, label)
    expect_pc(cpu, 0x0C, f"After {label}")


@cocotb.test()
async def test_lui_writeback(dut):
    """Check that LUI writes the shifted immediate regardless of the PC."""
    await check_upper_immediate(dut, LUI, 0x12345, 0x12345000, "LUI")


@cocotb.test()
async def test_auipc_uses_current_pc(dut):
    """Check that AUIPC adds the instruction's own byte address."""
    await check_upper_immediate(dut, AUIPC, 0x12345, 0x12345008, "AUIPC")


@cocotb.test()
async def test_zero_upper_immediate(dut):
    """Check that a zero immediate writes zero for LUI and the PC for AUIPC."""
    await check_upper_immediate(dut, LUI, 0, 0, "LUI with zero immediate")
    await check_upper_immediate(dut, AUIPC, 0, 8, "AUIPC with zero immediate")


@cocotb.test()
async def test_upper_immediate_high_bits(dut):
    """Check that bit 31 survives LUI and that AUIPC handles an all-ones immediate."""
    await check_upper_immediate(dut, LUI, 0x80000, 0x80000000, "LUI with bit 31 set")
    await check_upper_immediate(dut, AUIPC, 0xFFFFF, 0xFFFFF008, "AUIPC with all-ones immediate")


@cocotb.test()
async def test_upper_immediate_discards_writes_to_x0(dut):
    """Check that neither instruction changes the backing slot for x0."""
    await check_upper_immediate(dut, LUI, 1, 0xCAFEBABE, "LUI to x0", rd=0)
    await check_upper_immediate(dut, AUIPC, 1, 0xCAFEBABE, "AUIPC to x0", rd=0)


@cocotb.test()
async def test_lui_then_addi_builds_a_constant(dut):
    """Check that ADDI reads the LUI result and adds a negative low immediate."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[5].value = 0
    load_program(
        cpu,
        upper_immediate_instruction(LUI, 5, 0x12346),
        immediate_instruction(0, -0x544, rd=5, rs1=5),
    )

    await execute_instruction(dut)
    expect_register(cpu, 5, 0x12346000, "LUI before dependent ADDI")
    await execute_instruction(dut)
    expect_register(cpu, 5, 0x12345ABC, "Dependent ADDI")
    expect_pc(cpu, 8, "After LUI and ADDI")
