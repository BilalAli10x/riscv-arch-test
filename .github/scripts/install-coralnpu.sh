#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Build the Coral NPU highmem Verilator testbench (RvvCoreMiniHighmemAxi) for CI.
# Usage: install-coralnpu.sh <install-dir>
# Cache key derives from sha256(this file); bump the pins below to invalidate.
# Needs git, curl, a C++17 compiler, Bazel (Bazelisk is downloaded if absent), and the lz4 headers.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
INSTALL_DIR="${1:?Usage: install-coralnpu.sh <install-dir>}"
mkdir -p "$INSTALL_DIR/bin"
INSTALL_DIR="$(cd "$INSTALL_DIR" && pwd)"

# google-coral/coralnpu d9c79ff plus the read-only-zero mhpmcounter/mhpmevent CSRs and vcsr that
# the standard M-mode setup needs (BilalAli10x/coralnpu, branch act4-mmode-up).
CORALNPU_REPO="${CORALNPU_REPO:-https://github.com/BilalAli10x/coralnpu.git}"
CORALNPU_COMMIT="${CORALNPU_COMMIT:-cdf250e53cca510f60aac7496fa079ce12667c71}"
BAZELISK_VERSION="v1.27.0"
TARGET="//tests/verilator_sim:rvv_core_mini_highmem_axi_sim"

# 1. Bazelisk: reads the Bazel version from the checkout's .bazelversion.
BAZEL="$(command -v bazelisk || command -v bazel || true)"
if [ -z "$BAZEL" ]; then
  curl -fsSL -o "$INSTALL_DIR/bazelisk" \
    "https://github.com/bazelbuild/bazelisk/releases/download/$BAZELISK_VERSION/bazelisk-linux-amd64"
  chmod +x "$INSTALL_DIR/bazelisk"
  BAZEL="$INSTALL_DIR/bazelisk"
fi

# 2. Clone Coral NPU at the pinned commit.
rm -rf "$INSTALL_DIR/coralnpu"
git init -q "$INSTALL_DIR/coralnpu"
(
  cd "$INSTALL_DIR/coralnpu"
  git remote add origin "$CORALNPU_REPO"
  git fetch -q --depth 1 origin "$CORALNPU_COMMIT"
  git checkout -q FETCH_HEAD
)

# 3. Build the simulator and copy it out of the Bazel tree. It links only system libraries.
(
  cd "$INSTALL_DIR/coralnpu"
  "$BAZEL" build -c opt --noshow_progress "$TARGET"
  install -m 755 "$("$BAZEL" cquery -c opt --output=files "$TARGET" 2>/dev/null)" \
    "$INSTALL_DIR/bin/coralnpu_rvv_highmem_sim"
  "$BAZEL" shutdown
)

"$INSTALL_DIR/bin/coralnpu_rvv_highmem_sim" --help >/dev/null 2>&1 || true

# 4. Install the per-test runner that run_cmd.txt calls.
install -m 0755 "$SCRIPT_DIR/run-coralnpu.sh" "$INSTALL_DIR/bin/run-coralnpu.sh"
echo "install-coralnpu.sh: installed $INSTALL_DIR/bin/coralnpu_rvv_highmem_sim"
