// rvmodel_macros.h
// RVMODEL macro definitions for the Coral NPU (google-coral/coralnpu), highmem Verilator testbench.
// SPDX-License-Identifier: Apache-2.0

#ifndef _RVMODEL_MACROS_H
#define _RVMODEL_MACROS_H

// The testbench has no tohost device in this build: it ends the run when the core halts or faults.
// The only DUT data is the register save area of the vcsr trap handler below.
#define RVMODEL_DATA_SECTION \
  .p2align 2             ;\
  coral_trap_save:       ;\
    .word 0, 0, 0        ;\

##### BOOT #####

// Coral NPU implements vstart, vxsat and vxrm but not vcsr (0x00F, required by RVV 1.0 section 3.5):
// see CsrAddress in hdl/chisel/src/coralnpu/scalar/Csr.scala. ACT writes vcsr in its vector setup and
// the fixed-point tests set vxrm through csrsi/csrci vcsr. RVMODEL_BOOT installs an M-mode handler
// that emulates only those forms (CSRRW/CSRRS/CSRRC and their immediate forms on vcsr, with rd = x0
// and an immediate or x0 source) by updating vxrm and vxsat, then returns past the instruction.
// Every other trap ends the test with ebreak (fail), as no other trap is expected here.
#define RVMODEL_BOOT                                                     \
  LA(t0, coral_trap_handler)                                             ;\
  csrw mtvec, t0                                                        ;\
  j coral_boot_done                                                     ;\
  .p2align 2                                                            ;\
  coral_trap_handler:                                                   ;\
    csrrw t0, mscratch, t0       /* t0 saved in mscratch */             ;\
    LA(t0, coral_trap_save)                                              ;\
    sw t1, 0(t0)                                                        ;\
    sw t2, 4(t0)                                                        ;\
    sw t3, 8(t0)                                                        ;\
    csrr t1, mcause                                                     ;\
    LI(t2, 2)                     /* illegal instruction */              ;\
    bne t1, t2, coral_trap_fail                                         ;\
    csrr t1, mtval               /* faulting instruction */             ;\
    andi t2, t1, 0x7f                                                   ;\
    LI(t3, 0x73)                  /* SYSTEM */                           ;\
    bne t2, t3, coral_trap_fail                                         ;\
    srli t2, t1, 20                                                     ;\
    LI(t3, 0x00f)                 /* vcsr */                             ;\
    bne t2, t3, coral_trap_fail                                         ;\
    srli t2, t1, 7                                                      ;\
    andi t2, t2, 0x1f            /* rd */                               ;\
    bnez t2, coral_trap_fail                                            ;\
    srli t3, t1, 15                                                     ;\
    andi t3, t3, 0x1f            /* uimm, or rs1 index */               ;\
    srli t2, t1, 12                                                     ;\
    andi t2, t2, 0x4             /* funct3[2]: immediate form */        ;\
    bnez t2, 1f                                                         ;\
    bnez t3, coral_trap_fail     /* register source other than x0 */    ;\
  1:                             /* t3 = source operand */              ;\
    csrr t2, vxrm                                                       ;\
    slli t2, t2, 1                                                      ;\
    csrr t0, vxsat                                                      ;\
    or t2, t2, t0                /* t2 = old vcsr */                    ;\
    srli t0, t1, 12                                                     ;\
    andi t0, t0, 0x3             /* 1 write, 2 set, 3 clear */          ;\
    addi t0, t0, -2                                                     ;\
    bltz t0, 2f                                                         ;\
    beqz t0, 3f                                                         ;\
    not t3, t3                                                          ;\
    and t3, t2, t3               /* clear */                            ;\
    j 2f                                                                ;\
  3:                                                                    ;\
    or t3, t2, t3                /* set */                              ;\
  2:                             /* t3 = new vcsr */                    ;\
    andi t0, t3, 1                                                      ;\
    csrw vxsat, t0                                                      ;\
    srli t0, t3, 1                                                      ;\
    andi t0, t0, 3                                                      ;\
    csrw vxrm, t0                                                       ;\
    csrr t0, mepc                                                       ;\
    addi t0, t0, 4                                                      ;\
    csrw mepc, t0                                                       ;\
    LA(t0, coral_trap_save)                                              ;\
    lw t1, 0(t0)                                                        ;\
    lw t2, 4(t0)                                                        ;\
    lw t3, 8(t0)                                                        ;\
    csrrw t0, mscratch, t0       /* restore t0 */                       ;\
    mret                                                                ;\
  coral_trap_fail:                                                      ;\
    ebreak                       /* simulator fault: test fails */      ;\
    j coral_trap_fail                                                   ;\
  coral_boot_done:                                                      ;\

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
