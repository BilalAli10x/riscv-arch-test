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

`rvmodel_macros.h` defines `STANDARD_SM_SUPPORTED`, so ACT boots each test through its standard
M-mode setup and installs its trap handler. That setup clears `mhpmevent3`-`31`, and the vector
setup writes `vcsr`. Upstream Coral NPU has neither: `mhpmcounter3`-`31`, `mhpmcounter3h`-`31h`
and `mhpmevent3`-`31`, which the privileged specification requires at least as read-only zero,
and `vcsr`, which RVV 1.0 requires, raise an illegal-instruction exception. `install-coralnpu.sh`
therefore builds a Coral NPU commit that adds them on top of upstream `a53eaab`: the counters read
0 and ignore writes, and `vcsr` reads and writes `vxrm` and `vxsat`.

Coral NPU executes vector arithmetic and scalar moves with a nonzero `vstart` instead of raising an
illegal-instruction exception, which RVV 1.0 permits. `sail.json` sets
`V.vstart.zero_required` to match.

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

On the commit pinned in `install-coralnpu.sh`, all 764 tests in the suites that run pass:

| Suite   | Tests | Suite     | Tests | Suite      | Tests |
| ------- | ----- | --------- | ----- | ---------- | ----- |
| `I`     | 38    | `Zbb`     | 18    | `Zve32x`   | 509   |
| `M`     | 8     | `Zfbfmin` | 6     | `Zve32f`   | 67    |
| `Zmmul` | 4     | `Zicclsm` | 7     | `Zvfbfmin` | 2     |
| `F`     | 80    | `Zicsr`   | 6     | `Zvfbfwma` | 2     |
| `Sm`    | 16    | `ZicsrF`  | 1     |            |       |

`ci.yaml` lists the excluded suites and tests and the reason for each:

- `I-fence`: FENCE with nonzero `fm`, `rs1` or `rd` raises an illegal-instruction exception.
- `Zba`: listed in Coral NPU's documentation, but `sh1add`, `sh2add` and `sh3add` are not decoded.
- `Zifencei`: the test writes instructions to the ITCM, which the LSU cannot write.
- `InterruptsSm`: the testbench has no interrupt source; see [Interrupts](#interrupts).
- `Sm_inst`, `Exceptions_Sm`: EBREAK halts the testbench with a fault instead of raising a
  breakpoint exception.
- `Sm_csr_insufficient_priv`: `dcsr` is readable in M-mode. The debug specification allows access
  only in Debug Mode.
- `Sm_mstatus_sd`, `Sm_mcsr_access`, `Sm_F`, `Sm_VF_M`, `Sm_V_vset_M`, `Exceptions_F` and
  `Sm_mcsr_walk`: `mstatus.FS` and `mstatus.VS` cannot be Off; a write of 0 sets them to Dirty.
  Sail has no setting for this set of states. `Sm_mcsr_walk-01` also fails because `mie` has
  writable MSIE, MTIE and MEIE bits while the configuration declares no machine interrupts.
- `ExceptionsZve32x`, `ExceptionsZve32f`: with a nonzero `vstart`, `vstart` > `vl` or `vill`
  set, most tests hang or hit an LSU assertion, and the rest fail a check.
- `vmv.s.x`, `vfmv.s.f`, `vwredsum[u].vs` and the `vred*`/`vfred*` reductions: with `vl` = 0 they
  write element 0 of `vd`, which RVV 1.0 forbids. The second part of each `vred*.vs` test also
  does not fit in the DTCM.

To run the same set:

```bash
.github/scripts/install-coralnpu.sh ~/coralnpu-sim
export PATH=~/coralnpu-sim/bin:$PATH
EXCLUDE_EXTENSIONS=$(sed -n 's/^  - //p' config/cores/coralnpu/ci.yaml | paste -sd,) \
  make coralnpu-rv32imf-zve32f
```
