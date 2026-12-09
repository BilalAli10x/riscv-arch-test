// rvmodel_macros.h
// RVMODEL macro definitions for the Coral NPU (google-coral/coralnpu), highmem Verilator testbench.
// SPDX-License-Identifier: Apache-2.0

#ifndef _RVMODEL_MACROS_H
#define _RVMODEL_MACROS_H

// The testbench has no tohost device in this build: it ends the run when the core halts or faults.
#define RVMODEL_DATA_SECTION

#define STANDARD_SM_SUPPORTED

##### BOOT #####

// No DUT-specific boot code. The standard M-mode setup (RVTEST_BOOT_TO_MMODE) needs
// mhpmevent3-31, and the vector setup writes vcsr. Coral NPU implements both from the commit
// pinned in .github/scripts/install-coralnpu.sh.
//#define RVMODEL_BOOT

// Coral NPU raises no access faults inside its TCMs, and the testbench has nothing outside them.
//#define RVMODEL_ACCESS_FAULT_ADDRESS

##### INTERRUPTS #####

// The YAML declares no machine interrupts (the testbench has no CLINT or interrupt source), so
// only the two delays that the standard M-mode always requires are defined.
#define RVMODEL_INTERRUPT_LATENCY 10
#define RVMODEL_TIMER_INT_SOON_DELAY 10000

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
