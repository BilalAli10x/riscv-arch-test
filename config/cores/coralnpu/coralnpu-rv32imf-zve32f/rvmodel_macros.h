// rvmodel_macros.h
// RVMODEL macro definitions for the Coral NPU (google-coral/coralnpu), highmem Verilator testbench.
// SPDX-License-Identifier: Apache-2.0

#ifndef _RVMODEL_MACROS_H
#define _RVMODEL_MACROS_H

// The testbench has no tohost device in this build: it ends the run when the core halts or faults.
#define RVMODEL_DATA_SECTION

// STANDARD_SM_SUPPORTED is deliberately not defined. Coral NPU implements M-mode, but not
// mhpmcounter3-31, mhpmcounter3h-31h or mhpmevent3-31, which the privileged specification requires
// at least as read-only zero. An access to any of them raises an illegal-instruction exception, so
// the standard M-mode setup (which clears mhpmevent3-31) traps. Without a standard M-mode, ACT runs
// the unprivileged suites without its trap handler and skips the privileged suites.

##### TERMINATION #####

// Same convention as Coral NPU's riscv-tests environment (third_party/riscv-tests/env/p/riscv_test.h):
// mpause (0x08000073) halts the core and the simulator exits 0; ebreak raises io_fault and the
// simulator exits 1.
#define RVMODEL_HALT_PASS  \
  .word 0x08000073        ;\
  self_loop_pass:         ;\
    j self_loop_pass      ;\

#define RVMODEL_HALT_FAIL \
  ebreak                  ;\
  self_loop_fail:         ;\
    j self_loop_fail      ;\

##### IO #####

// The testbench has no console.
#define RVMODEL_IO_WRITE_STR(_R1, _R2, _R3, _STR_PTR)

#endif // _RVMODEL_MACROS_H
