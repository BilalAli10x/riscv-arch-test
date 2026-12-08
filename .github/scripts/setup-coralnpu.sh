#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Set up the environment for Coral NPU after install / cache restore
# Usage: setup-coralnpu.sh <install-dir>
set -euo pipefail
INSTALL_DIR="${1:?Usage: setup-coralnpu.sh <install-dir>}"
echo "$INSTALL_DIR/bin" >>"$GITHUB_PATH"
