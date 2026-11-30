import cocotb

from test_cpu_alu import execute_instruction, expect_register, immediate_instruction, load_program
from test_frontend import NOP, reset_cpu


def jal(rd, offset):
    """Encode JAL with a destination register and a signed byte offset."""
    assert -(1 << 20) <= offset < (1 << 20) and offset % 2 == 0
    immediate = offset & 0x1FFFFF
    return (
        ((immediate >> 20) & 1) << 31
        | ((immediate >> 1) & 0x3FF) << 21
        | ((immediate >> 11) & 1) << 20
        | ((immediate >> 12) & 0xFF) << 12
        | rd << 7
        | 0x6F
    )


def jalr(rd, rs1, offset=0, *, funct3=0):
    """Encode JALR, optionally overriding funct3 to make a reserved encoding."""
    assert -2048 <= offset <= 2047
    return (offset & 0xFFF) << 20 | rs1 << 15 | funct3 << 12 | rd << 7 | 0x67


def expect_pc(cpu, expected, instruction):
    """Check the current byte address and identify the instruction on failure."""
    actual = int(cpu.PC.value)
    assert actual == expected, f"{instruction}: expected PC=0x{expected:X}, got 0x{actual:X}"


@cocotb.test()
async def test_jal_call_and_jalr_return(dut):
    """Check the link, function body, and continuation of a call and return."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[0].value = 99  # A write to x0 must leave the backing slot alone.
    cpu.cpuRegisters[1].value = 0xFFFFFFFF
    cpu.cpuRegisters[6].value = 99
    load_program(
        dut,
        jal(1, 12),                               # 0x00: call
        immediate_instruction(0, 1, rd=6, rs1=5),  # 0x04: use the function result
        NOP,                                      # 0x08
        immediate_instruction(0, 7, rd=5, rs1=0),  # 0x0C: function body
        jalr(0, 1),                               # 0x10: return
    )

    await execute_instruction(dut)
    expect_pc(cpu, 12, "JAL")
    expect_register(cpu, 1, 4, "JAL link")
    expect_register(cpu, 6, 99, "Return site before the function runs")

    await execute_instruction(dut)
    expect_register(cpu, 5, 7, "Instruction at the call target")

    await execute_instruction(dut)
    expect_pc(cpu, 4, "JALR return")
    expect_register(cpu, 0, 99, "JALR discards its link when rd=x0")

    await execute_instruction(dut)
    expect_register(cpu, 6, 8, "Instruction at the return address")


@cocotb.test()
async def test_jal_backward(dut):
    """Check that JAL sign-extends a negative offset and saves the next address."""
    cpu = await reset_cpu(dut)
    load_program(dut, NOP, NOP, jal(5, -8))

    await execute_instruction(dut)
    await execute_instruction(dut)
    await execute_instruction(dut)
    expect_pc(cpu, 0, "Backward JAL from 0x08")
    expect_register(cpu, 5, 12, "Backward JAL link")


@cocotb.test()
async def test_jalr_clears_bit_zero_after_addition(dut):
    """Check that JALR masks an odd target after adding the signed offset."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[2].value = 16
    load_program(
        dut,
        NOP,
        jalr(5, 2, -3),                           # 0x04: raw target 13, masked target 12
        NOP,
        immediate_instruction(0, 9, rd=6, rs1=0),  # 0x0C: target
    )

    await execute_instruction(dut)
    await execute_instruction(dut)
    expect_pc(cpu, 12, "JALR with a negative offset and an odd raw target")
    expect_register(cpu, 5, 8, "JALR link")

    await execute_instruction(dut)
    expect_register(cpu, 6, 9, "Instruction at the masked target")


@cocotb.test()
async def test_reserved_jalr_encoding_does_not_jump_or_link(dut):
    """Check that a reserved JALR encoding advances without writing a link."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[2].value = 12
    cpu.cpuRegisters[5].value = 0xCAFEBABE
    load_program(dut, jalr(5, 2, funct3=1))

    await execute_instruction(dut)
    expect_pc(cpu, 4, "Reserved JALR encoding")
    expect_register(cpu, 5, 0xCAFEBABE, "Reserved JALR encoding")
