# This file is public domain, it can be freely copied without restrictions.
# SPDX-License-Identifier: CC0-1.0

# Makefile

# The simulator we want to run our tests with.
SIM = verilator

# The top-level language of the design (verilog or vhdl).
TOPLEVEL_LANG = verilog

# List of Verilog source files.
VERILOG_SOURCES = $(CURDIR)/../src/alu_pkg.sv \
                  $(CURDIR)/../src/alu.sv \
                  $(CURDIR)/../src/cpu.sv \
                  $(CURDIR)/../src/top.sv

# The name of the toplevel module/entity in your design.
COCOTB_TOPLEVEL = top
VERILOG_INCLUDE_DIRS = $(CURDIR)/../src

# The Python modules which contain your testcases.
# The current directory is included in the Python path,
# so you can just specify the module name without the .py extension.
COCOTB_TEST_MODULES = test_frontend

# Enable waveform generation.
COMPILE_ARGS += --trace
SIM_ARGS += --trace --trace-file $(SIM_BUILD)/dump.vcd

# Includes cocotb's Makefiles which define the build and simulation flows for each supported simulator.
# This must be included *after* all of the variables above are defined.
include $(shell cocotb-config --makefiles)/Makefile.sim
