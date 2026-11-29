from enum import IntEnum

import cocotb
from cocotb.triggers import Timer


class Op(IntEnum):
    """Values from src/enums_pkg.sv."""

    ADD = 0
    SUB = 1
    SLL = 2
    SLT = 3
    SLTU = 4
    XOR = 5
    SRL = 6
    SRA = 7
    OR = 8
    AND = 9


async def expect_result(dut, expected):
    """Let the combinational ALU settle, then check its result."""
    await Timer(1, unit="ns")
    actual = int(dut.result.value)
    assert actual == expected, f"Expected 0x{expected:08X}, got 0x{actual:08X}"


async def check_cases(dut, cases):
    """Drive each ALU input vector and report the operands if it fails."""
    for op, a, b, expected in cases:
        dut.aluOp.value = op.value
        dut.operandA.value = a
        dut.operandB.value = b
        try:
            await expect_result(dut, expected)
        except AssertionError as error:
            raise AssertionError(f"{op.name}(0x{a:08X}, 0x{b:08X}): {error}") from error


@cocotb.test()
async def test_result_updates(dut):
    """Check that changing either operand or the operation updates the result."""
    dut.aluOp.value = Op.ADD.value
    dut.operandA.value = 7
    dut.operandB.value = 2
    await expect_result(dut, 9)

    dut.operandB.value = 3
    await expect_result(dut, 10)

    dut.aluOp.value = Op.SUB.value
    await expect_result(dut, 4)

    dut.operandA.value = 0
    await expect_result(dut, 0xFFFFFFFD)


@cocotb.test()
async def test_shifts(dut):
    """Check shift direction, sign fill, and masking of the shift amount."""
    await check_cases(dut, [
        (Op.SLL, 1, 31, 0x80000000),
        (Op.SRL, 0x80000000, 1, 0x40000000),
        (Op.SRA, 0x80000000, 1, 0xC0000000),
        (Op.SLL, 1, 33, 2),
        (Op.SRL, 0x80000000, 33, 0x40000000),
        (Op.SRA, 0x80000000, 33, 0xC0000000),
        (Op.SRA, 0x80000000, 0, 0x80000000),
        (Op.SLL, 0x80000001, 32, 0x80000001),
        (Op.SRL, 0x80000000, 31, 1),
        (Op.SRA, 0x80000000, 31, 0xFFFFFFFF),
        (Op.SRA, 0x7FFFFFFF, 31, 0),
    ])


@cocotb.test()
async def test_comparisons(dut):
    """Check that signed and unsigned comparisons interpret the sign bit correctly."""
    await check_cases(dut, [
        (Op.SLT, 0x80000000, 1, 1),
        (Op.SLTU, 0x80000000, 1, 0),
        (Op.SLT, 1, 0x80000000, 0),
        (Op.SLTU, 1, 0x80000000, 1),
        (Op.SLT, 0xFFFFFFFF, 0xFFFFFFFF, 0),
        (Op.SLTU, 0xFFFFFFFF, 0xFFFFFFFF, 0),
        (Op.SLT, 0x80000000, 0xFFFFFFFF, 1),
        (Op.SLT, 0xFFFFFFFF, 0x80000000, 0),
        (Op.SLTU, 0, 0xFFFFFFFF, 1),
    ])


@cocotb.test()
async def test_arithmetic_and_bitwise(dut):
    """Check 32-bit wraparound and the three bitwise operations."""
    await check_cases(dut, [
        (Op.ADD, 0xFFFFFFFF, 1, 0),
        (Op.SUB, 0, 1, 0xFFFFFFFF),
        (Op.ADD, 0x7FFFFFFF, 1, 0x80000000),
        (Op.SUB, 0x80000000, 1, 0x7FFFFFFF),
        (Op.AND, 0xA5, 0x3C, 0x24),
        (Op.OR, 0xA5, 0x3C, 0xBD),
        (Op.XOR, 0xA5, 0x3C, 0x99),
    ])
