import cocotb

from test_cpu_alu import execute_instruction, expect_register, load_program
from test_frontend import reset_cpu, step
from test_jumps import expect_pc
from test_loads import load

SB, SH, SW = 0b000, 0b001, 0b010
DATA_ADDRESS = 0x100
INITIAL_WORD = 0x12345678
SOURCE_WORD = 0xAABBCCDD


def store(funct3, offset, base=1):
    """Encode a store with x2 as the data source."""
    assert -2048 <= offset <= 2047
    immediate = offset & 0xFFF
    return (
        (immediate >> 5) << 25
        | 2 << 20
        | base << 15
        | funct3 << 12
        | (immediate & 0x1F) << 7
        | 0x23
    )


async def enter_store(dut):
    """Step to STORE while checking that fetch and register read cannot write RAM."""
    for _ in range(4):
        assert int(dut.byteToWriteMask.value) == 0, "Memory write before STORE"
        await step(dut)


@cocotb.test()
async def test_store_byte_lanes(dut):
    """Check that SB targets every byte lane and preserves its neighbors."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = DATA_ADDRESS + 4
    cpu.cpuRegisters[2].value = SOURCE_WORD
    word = dut.instructionMemory.mem[DATA_ADDRESS >> 2]
    load_program(dut, *(store(SB, lane - 4) for lane in range(4)))
    expected_words = (0x123456DD, 0x1234DD78, 0x12DD5678, 0xDD345678)

    for lane, expected in enumerate(expected_words):
        word.value = INITIAL_WORD
        await enter_store(dut)
        expect_pc(cpu, lane * 4, "SB before the write edge")
        assert int(dut.addressToRead.value) == DATA_ADDRESS + lane
        assert int(dut.byteToWriteMask.value) == 1 << lane
        assert int(dut.readMem.value) == 0
        assert int(word.value) == INITIAL_WORD, "SB wrote before the STORE clock edge"

        await step(dut)
        assert int(word.value) == expected, f"SB lane {lane}: got 0x{int(word.value):08X}"
        assert int(dut.byteToWriteMask.value) == 0
        expect_pc(cpu, (lane + 1) * 4, "SB after retirement")


@cocotb.test()
async def test_store_halfwords(dut):
    """Check both aligned halfword masks and preservation of the other half."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = DATA_ADDRESS
    cpu.cpuRegisters[2].value = SOURCE_WORD
    word = dut.instructionMemory.mem[DATA_ADDRESS >> 2]
    load_program(dut, store(SH, 0), store(SH, 2))

    for mask, expected in ((0b0011, 0x1234CCDD), (0b1100, 0xCCDD5678)):
        word.value = INITIAL_WORD
        await enter_store(dut)
        assert int(dut.byteToWriteMask.value) == mask
        await step(dut)
        assert int(word.value) == expected, f"SH mask {mask:04b}: got 0x{int(word.value):08X}"


@cocotb.test()
async def test_store_word_then_load(dut):
    """Check SW writeback to memory, suppressed register writeback, and dependent LW."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = DATA_ADDRESS - 4
    cpu.cpuRegisters[2].value = SOURCE_WORD
    cpu.cpuRegisters[4].value = 0xCAFEBABE  # The store offset occupies the usual rd bits.
    word = dut.instructionMemory.mem[DATA_ADDRESS >> 2]
    word.value = INITIAL_WORD
    load_program(dut, store(SW, 4), load(0b010, 4))

    await enter_store(dut)
    assert int(dut.byteToWriteMask.value) == 0b1111
    await step(dut)
    assert int(word.value) == SOURCE_WORD
    expect_register(cpu, 4, 0xCAFEBABE, "SW has no register destination")

    await execute_instruction(dut)
    await step(dut)  # LOAD reads memory.
    await step(dut)  # WAIT_DATA writes the result.
    expect_register(cpu, 5, SOURCE_WORD, "LW following SW")
    expect_pc(cpu, 8, "After SW and LW")


@cocotb.test()
async def test_suppressed_store_writes(dut):
    """Check that misalignment, reserved encodings, and out-of-range addresses preserve RAM."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = DATA_ADDRESS
    cpu.cpuRegisters[2].value = SOURCE_WORD
    word = dut.instructionMemory.mem[DATA_ADDRESS >> 2]
    word.value = INITIAL_WORD
    # The out-of-range address would alias DATA_ADDRESS if its upper bits were ignored.
    cpu.cpuRegisters[3].value = 0x40000 + DATA_ADDRESS
    load_program(dut, store(SH, 1), store(SW, 2), store(0b011, 0), store(SW, 0, base=3))

    for index, label in enumerate(("misaligned SH", "misaligned SW", "reserved store", "out-of-range SW")):
        await enter_store(dut)
        expected_mask = 0b1111 if label == "out-of-range SW" else 0
        assert int(dut.byteToWriteMask.value) == expected_mask, label
        if label != "reserved store":
            await step(dut)
        expect_pc(cpu, (index + 1) * 4, label)
        assert int(word.value) == INITIAL_WORD, f"{label} modified RAM"


@cocotb.test()
async def test_reset_cancels_pending_store(dut):
    """Assert reset before the store edge and check that RAM is unchanged."""
    cpu = await reset_cpu(dut)
    cpu.cpuRegisters[1].value = DATA_ADDRESS
    cpu.cpuRegisters[2].value = SOURCE_WORD
    word = dut.instructionMemory.mem[DATA_ADDRESS >> 2]
    word.value = INITIAL_WORD
    load_program(dut, store(SW, 0))

    await enter_store(dut)
    assert int(dut.byteToWriteMask.value) == 0b1111
    await reset_cpu(dut)
    assert int(word.value) == INITIAL_WORD, "Store committed during reset"
    assert int(dut.byteToWriteMask.value) == 0
    expect_pc(cpu, 0, "Reset during STORE")
