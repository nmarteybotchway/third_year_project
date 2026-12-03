from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import cocotb
from cocotb.clock import Clock
from cocotb.triggers import FallingEdge, Timer, with_timeout

from test_cpu_alu import load_program

TEST_DIR = Path(__file__).resolve().parent
FIRMWARE_DIR = TEST_DIR.parent / "firmware"
CLOCK_PERIOD_NS = 20
# Match the RTL's rounded divisor for 50 MHz and 115200 baud.
BIT_PERIOD_NS = 434 * CLOCK_PERIOD_NS


def build_echo_image():
    """Link the echo firmware at reset address zero and return its hex words."""
    with TemporaryDirectory(prefix="uart-echo-") as directory:
        elf = Path(directory) / "echo.elf"
        binary = elf.with_suffix(".bin")
        hex_image = elf.with_suffix(".hex")
        subprocess.run(
            [
                "clang", "--target=riscv32-unknown-elf", "-march=rv32im",
                "-mabi=ilp32", "-O2", "-ffreestanding", "-nostdlib",
                "-fuse-ld=lld", "-Wl,-T,bootloader/bootloader.ld", "-I.",
                "start.S", "uart.c", str(TEST_DIR / "uart_echo.c"), "-o", str(elf),
            ],
            cwd=FIRMWARE_DIR,
            check=True,
        )
        subprocess.run(["llvm-objcopy", "-O", "binary", elf, binary], check=True)
        subprocess.run(
            [sys.executable, FIRMWARE_DIR / "bin_to_hex.py", binary, hex_image],
            check=True,
        )
        return [int(word, 16) for word in hex_image.read_text().splitlines()]


async def send_byte(serial, byte):
    """Drive one 8N1 frame, with the least significant data bit first."""
    frame = [0, *((byte >> index) & 1 for index in range(8)), 1]
    for bit in frame:
        serial.value = bit
        await Timer(BIT_PERIOD_NS, unit="ns")


async def receive_byte(serial):
    """Wait for a start bit and decode the byte at the centers of its bits."""
    await with_timeout(FallingEdge(serial), 2, "ms")
    await Timer(BIT_PERIOD_NS // 2, unit="ns")
    assert int(serial.value) == 0, "UART start bit did not stay low"

    byte = 0
    for index in range(8):
        await Timer(BIT_PERIOD_NS, unit="ns")
        byte |= int(serial.value) << index

    await Timer(BIT_PERIOD_NS, unit="ns")
    assert int(serial.value) == 1, "UART stop bit was not high"
    return byte


@cocotb.test()
async def test_compiled_uart_echo(dut):
    """Boot linked C firmware and check its greeting and echo on the serial pins."""
    image = build_echo_image()
    dut.resetN.value = 0
    dut.uartRx.value = 1
    load_program(dut, *image)

    Clock(dut.clk, CLOCK_PERIOD_NS, unit="ns").start()
    await FallingEdge(dut.clk)
    await FallingEdge(dut.clk)
    dut.resetN.value = 1

    greeting = await receive_byte(dut.uartTx)
    assert greeting == ord("A"), f"Expected greeting 'A', got 0x{greeting:02X}"

    sent = 0xA6
    # Listen before driving RX, so an immediate echo cannot be missed.
    echo = cocotb.start_soon(receive_byte(dut.uartTx))
    await send_byte(dut.uartRx, sent)
    received = await echo
    assert received == sent, f"Expected echo 0x{sent:02X}, got 0x{received:02X}"
