import cocotb

from test_cpu_alu import (
    execute_instruction,
    expect_register,
    immediate_instruction,
    load_program,
    register_instruction,
)
from test_frontend import reset_cpu, step

WORD_MASK = 0xFFFFFFFF
MAX_DIVIDER_CYCLES = 40
DIV, DIVU, REM, REMU = 4, 5, 6, 7


def divide_instruction(funct3, *, rd=5):
    """Encode an RV32M divide or remainder instruction using its funct3 field."""
    return register_instruction(funct3, funct7=1, rd=rd)


async def start_division(dut, label):
    """Fetch the instruction, capture its operands, and check the divider start pulse."""
    cpu = dut.cpu
    await step(dut)  # Request the instruction
    await step(dut)  # Capture the memory response
    await step(dut)  # Read registers
    assert int(cpu.divStart.value) == 1, f"{label}: expected a start pulse"
    await step(dut)  # Divider accepts operands
    assert int(cpu.divBusy.value) == 1, f"{label}: divider did not start"
    assert int(cpu.divStart.value) == 0, f"{label}: start did not clear"
    assert int(cpu.divDone.value) == 0, f"{label}: done asserted at startup"


async def finish_division(dut, pc, rd, old_value, label):
    """Wait for done, checking that the PC and destination hold until retirement."""
    cpu = dut.cpu
    for _ in range(MAX_DIVIDER_CYCLES):
        assert int(cpu.PC.value) == pc, f"{label}: PC advanced before writeback"
        expect_register(cpu, rd, old_value, f"{label}: before writeback")
        assert int(cpu.divStart.value) == 0, f"{label}: divider restarted"
        if int(cpu.divDone.value):
            break
        assert int(cpu.divBusy.value) == 1, f"{label}: busy dropped before done"
        await step(dut)
    else:
        raise AssertionError(f"{label}: no done pulse within {MAX_DIVIDER_CYCLES} cycles")

    await step(dut)  # CPU retires the divide and writes back the saved result.
    assert int(cpu.PC.value) == pc + 4, f"{label}: PC did not advance one instruction"
    assert int(cpu.divDone.value) == 0, f"{label}: done lasted more than one cycle"
    assert int(cpu.divBusy.value) == 0, f"{label}: divider did not return to idle"


@cocotb.test()
async def test_divide_and_remainder_boundaries(dut):
    """Check all divide and remainder variants, including zero divisors and overflow."""
    cpu = await reset_cpu(dut)
    # Label, signed operation, dividend, divisor, quotient, remainder.
    cases = [
        ("positive operands", True, 7, 3, 2, 1),
        ("negative dividend", True, -7, 3, -2, -1),
        ("negative divisor", True, 7, -3, -2, 1),
        ("both negative", True, -7, -3, 2, -1),
        ("signed zero divisor", True, -7, 0, -1, -7),
        ("signed overflow", True, -(1 << 31), -1, -(1 << 31), 0),
        ("maximum unsigned dividend", False, 0xFFFFFFFF, 2, 0x7FFFFFFF, 1),
        ("dividend smaller than divisor", False, 3, 7, 0, 3),
        ("zero dividend", False, 0, 7, 0, 0),
        ("equal large operands", False, 0xFFFFFFFF, 0xFFFFFFFF, 1, 0),
        ("unsigned zero divisor", False, 0x80000000, 0, 0xFFFFFFFF, 0x80000000),
    ]

    program = []
    for _, signed, *_ in cases:
        program.extend((
            divide_instruction(DIV if signed else DIVU),
            divide_instruction(REM if signed else REMU, rd=6),
        ))
    load_program(dut, *program)

    for index, (label, _, a, b, quotient, remainder) in enumerate(cases):
        cpu.cpuRegisters[1].value = a & WORD_MASK
        cpu.cpuRegisters[2].value = b & WORD_MASK
        for offset, rd, expected, kind in (
            (0, 5, quotient, "quotient"),
            (1, 6, remainder, "remainder"),
        ):
            expected &= WORD_MASK
            sentinel = expected ^ WORD_MASK
            cpu.cpuRegisters[rd].value = sentinel
            case_label = f"{label} ({kind})"
            await start_division(dut, case_label)
            await finish_division(dut, 4 * (2 * index + offset), rd, sentinel, case_label)
            expect_register(cpu, rd, expected, case_label)


@cocotb.test()
async def test_divide_stalls_until_dependent_writeback(dut):
    """Check that a dependent ADDI reads the result after DIV writes it back."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 7
    cpu.cpuRegisters[2].value = 3
    cpu.cpuRegisters[5].value = 99
    load_program(dut, divide_instruction(DIV), immediate_instruction(0, 1, rd=6, rs1=5))

    await start_division(dut, "DIV")
    await finish_division(dut, 0, 5, 99, "DIV")
    expect_register(cpu, 5, 2, "DIV")

    await execute_instruction(dut)
    expect_register(cpu, 6, 3, "ADDI reading the DIV result")
    assert int(cpu.PC.value) == 8


@cocotb.test()
async def test_reset_aborts_busy_division(dut):
    """Reset an active divider and check for a late completion or writeback."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = 7
    cpu.cpuRegisters[2].value = 3
    cpu.cpuRegisters[5].value = 99
    load_program(dut, divide_instruction(DIV))

    await start_division(dut, "DIV interrupted by reset")
    for _ in range(5):
        await step(dut)
    assert int(cpu.divBusy.value) == 1, "Expected reset to interrupt a busy divider"

    await reset_cpu(dut)
    assert int(cpu.divBusy.value) == 0, "Divider stayed busy after reset"
    assert int(cpu.divDone.value) == 0, "Reset reported an aborted operation as done"
    assert int(cpu.PC.value) == 0
    expect_register(cpu, 5, 99, "Aborted DIV")

    # Fetch only NOPs for long enough that a stale operation would have completed.
    load_program(dut, *(immediate_instruction(0, 0, rd=0, rs1=0)
                        for _ in range(MAX_DIVIDER_CYCLES)))
    for _ in range(MAX_DIVIDER_CYCLES):
        await step(dut)
        assert int(cpu.divBusy.value) == 0, "Divider became busy again after reset"
        assert int(cpu.divDone.value) == 0, "Aborted operation completed after reset"
    expect_register(cpu, 5, 99, "Aborted DIV after waiting")
