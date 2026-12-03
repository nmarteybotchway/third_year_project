import cocotb
from cocotb.triggers import Timer

FETCH_INSTR = 0
WAIT_INSTR = 1
FETCH_REGS = 2
EXECUTE = 3
NOP = 0x00000013


async def step(dut):
    """Drive one rising edge and allow the RTL updates to settle."""
    dut.clk.value = 0
    await Timer(10, unit="ns")
    dut.clk.value = 1
    await Timer(10, unit="ns")


async def reset_cpu(dut):
    """Assert and release board reset, then return the CPU handle."""
    dut.uartRx.value = 1
    dut.resetN.value = 0
    await step(dut)
    dut.resetN.value = 1
    # The board wrapper takes two edges to release the CPU reset.
    await step(dut)
    await step(dut)
    return dut.cpu


def expect_fetch(cpu, address, word):
    """Check the fetched instruction word and the transition to register read."""
    pc = int(cpu.pc.value)
    actual = int(cpu.instr.value)
    assert pc == address and actual == word, (
        f"Expected instruction at byte address {address} to be 0x{word:08X}, "
        f"got PC={pc}, instr=0x{actual:08X}"
    )
    assert int(cpu.state.value) == FETCH_REGS


@cocotb.test()
async def test_reset_restores_fetch_state(dut):
    """Advance the CPU, reset it, and check that it restarts at address zero."""
    cpu = await reset_cpu(dut)
    dut.instructionMemory.mem[0].value = 0x00108293  # addi x5, x1, 1
    await step(dut)
    await step(dut)
    expect_fetch(cpu, 0, 0x00108293)
    await step(dut)
    await step(dut)
    assert int(cpu.pc.value) == 4, "Expected PC to advance before testing reset"

    dut.resetN.value = 0
    await step(dut)
    assert int(cpu.pc.value) == 0, "Reset should clear PC"
    assert int(cpu.state.value) == FETCH_INSTR, "Reset should return to fetch"
    assert int(cpu.instr.value) == NOP, "Reset should load a NOP"


@cocotb.test()
async def test_fetch_reads_two_consecutive_words(dut):
    """Check that byte addresses four bytes apart fetch consecutive instruction words."""
    cpu = await reset_cpu(dut)
    first = 0x00108293   # addi x5, x1, 1
    second = 0x00210313  # addi x6, x2, 2
    dut.instructionMemory.mem[0].value = first
    dut.instructionMemory.mem[1].value = second

    await step(dut)
    assert int(cpu.state.value) == WAIT_INSTR, "Expected to wait for the memory response"
    assert int(cpu.instr.value) == NOP, "CPU captured the instruction before memory responded"
    await step(dut)
    expect_fetch(cpu, 0, first)

    await step(dut)
    assert int(cpu.state.value) == EXECUTE, "Register read should lead to execute"
    await step(dut)
    assert int(cpu.state.value) == FETCH_INSTR, "Execute should lead back to fetch"

    await step(dut)
    await step(dut)
    expect_fetch(cpu, 4, second)


@cocotb.test()
async def test_decode_addi_with_negative_immediate(dut):
    """Check ADDI decoding, sign extension, and source register capture."""
    cpu = await reset_cpu(dut)
    instruction = 0xFFF08293  # addi x5, x1, -1
    dut.instructionMemory.mem[0].value = instruction
    cpu.cpuRegisters[1].value = 7

    await step(dut)
    await step(dut)
    expect_fetch(cpu, 0, instruction)
    assert int(cpu.isAluImmInstr.value) == 1, "Expected an ALU-immediate opcode"
    assert int(cpu.funct3.value) == 0, "Expected ADDI's funct3"
    assert int(cpu.rs1Id.value) == 1, "Expected source register x1"
    assert int(cpu.rdId.value) == 5, "Expected destination register x5"
    assert int(cpu.iImm.value) == 0xFFFFFFFF, "Expected sign-extended -1"

    await step(dut)
    assert int(cpu.rs1.value) == 7, "Expected the register-read stage to read x1"
