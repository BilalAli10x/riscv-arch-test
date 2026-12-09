<!--
SPDX-License-Identifier: Apache-2.0
-->

# ACT Configuration for the Coral NPU

[Coral NPU](https://github.com/google-coral/coralnpu) is a 32-bit RISC-V core (RV32IMF, Zba, Zbb,
Zfbfmin) with an RVV unit (Zve32x/Zve32f, VLEN 128). The configuration
`coralnpu-rv32imf-zve32f` targets the `RvvCoreMiniHighmemAxi` build and its Verilator testbench,
`//tests/verilator_sim:rvv_core_mini_highmem_axi_sim`.

## Memory map

The highmem build has separate tightly-coupled memories:

| Region | Base          | Size | Use                                                            |
| ------ | ------------- | ---- | -------------------------------------------------------------- |
| ITCM   | `0x0000_0000` | 1 MB | Code and read-only data. The LSU can read it but not write it. |
| DTCM   | `0x0010_0000` | 1 MB | Data, BSS and stack. Not executable.                           |

`link.ld` and the `memory.regions` in `sail.json` describe the same split. Sail requires
`MainMemory` to be writable, so the ITCM is an `IOMemory` region there.

## Machine mode

`rvmodel_macros.h` does not define `STANDARD_SM_SUPPORTED`. Coral NPU has M-mode CSRs, but not
`mhpmcounter3`-`31`, `mhpmcounter3h`-`31h` or `mhpmevent3`-`31`, which the privileged specification
requires at least as read-only zero. Accessing them raises an illegal-instruction exception, and
the standard M-mode setup clears `mhpmevent3`-`31`. ACT therefore runs the unprivileged suites
without its trap handler, and the privileged suites are not run.

## Vector CSR

Coral NPU implements `vstart`, `vxsat` and `vxrm` but not `vcsr`, which RVV 1.0 requires. ACT
writes `vcsr` in its vector setup, and the fixed-point tests set `vxrm` with `csrsi`/`csrci vcsr`.
`RVMODEL_BOOT` installs a trap handler that emulates only these accesses (CSRRW, CSRRS, CSRRC and
their immediate forms on `vcsr`, with `rd` = `x0` and an immediate or `x0` source) through `vxrm`
and `vxsat`. Any other trap ends the test as a failure.

## Interrupts

The core has `mie` bits for MEI, MSI and MTI, but the interrupt lines are top-level inputs and the
testbench has no CLINT or other device behind the AXI manager. The configuration declares the
three machine interrupts as not implemented and defines no `RVMODEL_MTIME*` or `RVMODEL_MSIP`
addresses.

## Building and running

`.github/scripts/install-coralnpu.sh <dir>` clones Coral NPU at a pinned commit, builds the
testbench with Bazel, and installs it as `<dir>/bin/coralnpu_rvv_highmem_sim`. With `<dir>/bin`
on `PATH`:

```bash
EXTENSIONS=I make coralnpu-rv32imf-zve32f
```

The tests end the way Coral NPU's own riscv-tests do: `mpause` halts the core on a pass and
`ebreak` faults it on a failure. The testbench in this build has no `tohost` watch or console, so
`run-coralnpu.sh` prints the `RVCP-SUMMARY` line from the simulator's result. The testbench also
exits 0 when its cycle limit is reached; `run-coralnpu.sh` reports that case as a failure.

## Results

On the commit pinned in `install-coralnpu.sh`, all 747 tests in the suites that run pass:

| Suite   | Tests | Suite     | Tests | Suite      | Tests |
| ------- | ----- | --------- | ----- | ---------- | ----- |
| `I`     | 38    | `Zbb`     | 18    | `Zve32x`   | 509   |
| `M`     | 8     | `Zfbfmin` | 6     | `Zve32f`   | 66    |
| `Zmmul` | 4     | `Zicclsm` | 7     | `Zvfbfmin` | 2     |
| `F`     | 80    | `Zicsr`   | 6     | `Zvfbfwma` | 2     |
|         |       | `ZicsrF`  | 1     |            |       |

`ci.yaml` lists the excluded suites and tests and the reason for each:

- `I-fence`: FENCE with nonzero `fm`, `rs1` or `rd` raises an illegal-instruction exception.
- `Zba`: listed in Coral NPU's documentation, but `sh1add`, `sh2add` and `sh3add` are not decoded.
- `Zifencei`: the test writes instructions to the ITCM, which the LSU cannot write.
- `Sm`, `Exceptions`, `InterruptsSm`: need a standard M-mode; see [Machine mode](#machine-mode).
- `Zve32f-vfmv.f.s`: changes `mstatus.FS` through a T-SBI call, which needs the M-mode trap handler.
- `vmv.s.x`, `vfmv.s.f`, `vwredsum[u].vs` and the `vred*`/`vfred*` reductions: with `vl` = 0 they
  write element 0 of `vd`, which RVV 1.0 forbids. The second part of each `vred*.vs` test also
  does not fit in the DTCM.

To run the same set:

```bash
.github/scripts/install-coralnpu.sh ~/coralnpu-sim
export PATH=~/coralnpu-sim/bin:$PWD/.github/scripts:$PATH
EXCLUDE_EXTENSIONS=$(sed -n 's/^  - //p' config/cores/coralnpu/ci.yaml | paste -sd,) \
  make coralnpu-rv32imf-zve32f
```
