# This file is public domain, it can be freely copied without restrictions.
# SPDX-License-Identifier: CC0-1.0

# Makefile

# The simulator we want to run our tests with.
SIM = verilator

# The top-level language of the design (verilog or vhdl).
TOPLEVEL_LANG = verilog

# List of Verilog source files.
VERILOG_SOURCES = $(CURDIR)/../src/enums_pkg.sv \
                  $(CURDIR)/../src/alu.sv \
                  $(CURDIR)/../src/multiplier.sv \
                  $(CURDIR)/../src/divider.sv \
                  $(CURDIR)/../src/cpu.sv \
                  $(CURDIR)/../src/memory.sv \
                  $(CURDIR)/../src/load_store_unit.sv \
                  $(CURDIR)/../src/peripherals/uart_tx.sv \
                  $(CURDIR)/../src/peripherals/uart_rx.sv \
                  $(CURDIR)/../src/peripherals/fifo.sv \
                  $(CURDIR)/../src/top.sv

# The name of the toplevel module/entity in your design.
COCOTB_TOPLEVEL = top
VERILOG_INCLUDE_DIRS = $(CURDIR)/../src
CUSTOM_COMPILE_DEPS += Makefile

# Testbenches load their own programs unless a startup image is supplied.
MEM_INIT_FILE ?=
ifeq ($(COCOTB_TOPLEVEL),top)
ifeq ($(SIM),verilator)
COMPILE_ARGS += -GMEM_INIT_FILE='"$(MEM_INIT_FILE)"'
endif
endif

# The Python modules which contain your testcases.
# The current directory is included in the Python path,
# so you can just specify the module name without the .py extension.
COCOTB_TEST_MODULES = test_frontend,test_cpu_alu,test_divider,test_jumps,test_branches,test_upper_immediates,test_loads,test_stores

# Enable waveform generation.
COMPILE_ARGS += --trace
SIM_ARGS += --trace --trace-file $(SIM_BUILD)/dump.vcd

.DEFAULT_GOAL := test
.PHONY: test test-alu
test: test-alu sim

test-alu:
	$(MAKE) sim COCOTB_TOPLEVEL=alu COCOTB_TEST_MODULES=test_alu \
	    VERILOG_SOURCES="$(CURDIR)/../src/enums_pkg.sv $(CURDIR)/../src/alu.sv" \
	    SIM_BUILD=$(SIM_BUILD)/alu COCOTB_RESULTS_FILE=$(SIM_BUILD)/alu/results.xml

# Include cocotb's build and simulation rules after defining the settings above.
include $(shell cocotb-config --makefiles)/Makefile.sim
