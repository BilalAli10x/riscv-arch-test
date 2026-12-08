/* SPDX-License-Identifier: Apache-2.0
 *
 * Linker script for the Coral NPU highmem build, which has separate tightly-coupled memories:
 *   ITCM 0x0000_0000, 1 MB: instruction fetch; the LSU may read but not write it.
 *   DTCM 0x0010_0000, 1 MB: loads and stores; not executable.
 * Code and read-only data go to ITCM. .data, .bss and the stack go to DTCM.
 * .text.rvmodel is last in ITCM so DUT and reference-model ELFs place test data at the same
 * addresses. Keep both regions in step with memory.regions in sail.json.
 */

ITCM_ORIGIN = 0x00000000;
ITCM_LENGTH = 0x00100000;
DTCM_ORIGIN = 0x00100000;
DTCM_LENGTH = 0x00100000;
NUM_HARTS = 1;
STACK_SIZE = 0x8000;

OUTPUT_ARCH( "riscv" )
ENTRY(rvtest_entry_point)

MEMORY
{
  itcm (rx) : ORIGIN = ITCM_ORIGIN, LENGTH = ITCM_LENGTH
  dtcm (rw) : ORIGIN = DTCM_ORIGIN, LENGTH = DTCM_LENGTH
}

PROVIDE(__stack_size = STACK_SIZE);
PROVIDE(__num_harts = NUM_HARTS);

SECTIONS
{
  .text.init ITCM_ORIGIN : { *(.text.init) } > itcm
  .text.rvtest . : { *(.text.rvtest) *(.text.rvtest.*) } > itcm
  .rodata . : { *(.rodata) *(.rodata.*) *(.srodata) *(.srodata.*) } > itcm
  . = ALIGN(0x1000);
  .text.rvmodel . : { *(.text.rvmodel) *(.text.rvmodel.*) *(.text) *(.text.*) } > itcm

  .data DTCM_ORIGIN : { *(.data) *(.data.*) *(.sdata) *(.sdata.*) } > dtcm
  . = ALIGN(16);
  .bss . : {
    __bss_start = .;
    *(.bss) *(.bss.*) *(.sbss) *(.sbss.*)
    . = ALIGN(16);
    __bss_end = .;
  } > dtcm
  . = ALIGN(16);
  __stack_bottom = .;
  . += __stack_size * __num_harts;
  __stack_top = .;
  . = ALIGN(0x1000);
  _end = .;
  ASSERT(_end <= DTCM_ORIGIN + DTCM_LENGTH, "ACT ELF exceeds DTCM; increase DTCM_LENGTH here and in sail.json")
}
