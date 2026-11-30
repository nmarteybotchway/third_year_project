import cocotb

from test_cpu_alu import (
    execute_instruction,
    expect_register,
    immediate_instruction,
    load_program,
)
from test_frontend import reset_cpu, step
from test_jumps import expect_pc


def load(funct3, offset, *, rd=5):
    """Encode a load using x1 as the base register."""
    return ((offset & 0xFFF) << 20) | (1 << 15) | (funct3 << 12) | (rd << 7) | 0x03


@cocotb.test()
async def test_load_variants(dut):
    """Check the five load encodings across byte lanes and extension modes."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 0x104
    dut.instruction_memory.MEM[0x100 >> 2].value = 0x80FFA17F
    cases = [
        ("LB low byte", 0b000, -4, 0x0000007F),
        ("LB second byte", 0b000, -3, 0xFFFFFFA1),
        ("LBU third byte", 0b100, -2, 0x000000FF),
        ("LBU highest byte", 0b100, -1, 0x00000080),
        ("LH low half", 0b001, -4, 0xFFFFA17F),
        ("LH high half", 0b001, -2, 0xFFFF80FF),
        ("LHU high half", 0b101, -2, 0x000080FF),
        ("LW", 0b010, -4, 0x80FFA17F),
    ]
    load_program(dut, *(load(funct3, offset) for _, funct3, offset, _ in cases))

    for index, (label, _, offset, expected) in enumerate(cases):
        sentinel = expected ^ 0xFFFFFFFF
        cpu.cpuRegisters[5].value = sentinel
        await execute_instruction(dut)  # The load enters LOAD instead of retiring.
        expect_pc(cpu, index * 4, label)
        expect_register(cpu, 5, sentinel, f"{label} before the read")
        assert int(dut.read_mem.value) == 1
        assert int(dut.address_to_read.value) == 0x104 + offset

        await step(dut)  # The memory registers the read data.
        expect_pc(cpu, index * 4, label)
        expect_register(cpu, 5, sentinel, f"{label} before writeback")
        assert int(dut.read_mem.value) == 0

        await step(dut)  # The load retires.
        expect_register(cpu, 5, expected, label)
        expect_pc(cpu, (index + 1) * 4, label)


@cocotb.test()
async def test_load_dependency_and_reserved_encodings(dut):
    """Check dependent writeback, discarded x0 writes, and reserved load encodings."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[0].value = 99
    cpu.cpuRegisters[1].value = 0x100
    dut.instruction_memory.MEM[0x100 >> 2].value = 41
    load_program(
        dut,
        load(0b010, 0),
        immediate_instruction(0, 1, rd=6, rs1=5),
        load(0b010, 0, rd=0),
        load(0b011, 0),
        load(0b110, 0),
        load(0b111, 0),
    )

    await execute_instruction(dut)
    await step(dut)
    await step(dut)
    await execute_instruction(dut)
    expect_register(cpu, 6, 42, "ADDI dependent on LW")

    await execute_instruction(dut)
    await step(dut)
    await step(dut)
    expect_register(cpu, 0, 99, "LW to x0")

    for next_pc in (16, 20, 24):
        await execute_instruction(dut)
        expect_pc(cpu, next_pc, "Reserved load encoding")
        expect_register(cpu, 5, 41, "Reserved load encoding")
