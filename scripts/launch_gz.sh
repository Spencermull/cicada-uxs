#!/usr/bin/env bash
#
# Launch Gazebo Harmonic with the hackathon compound world.
# Run this FIRST, then launch_sitl.sh in another terminal.
#
# Usage:
#   make gazebo                      # default world
#   scripts/launch_gz.sh             # same
#   scripts/launch_gz.sh my.sdf      # custom world file
#
set -euo pipefail

# Scripts live in scripts/; every path is resolved from the repo root.
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GZ_PLUGIN_DIR="${REPO_ROOT}/ardupilot_gazebo"
WORLD="${1:-${REPO_ROOT}/worlds/compound_ops.sdf}"

# Set up Gazebo resource paths
export GZ_SIM_RESOURCE_PATH="${REPO_ROOT}/worlds:${GZ_PLUGIN_DIR}/models:${GZ_PLUGIN_DIR}/worlds:${GZ_SIM_RESOURCE_PATH:-}"
export GZ_SIM_SYSTEM_PLUGIN_PATH="${GZ_PLUGIN_DIR}/build:${GZ_SIM_SYSTEM_PLUGIN_PATH:-}"

if [ ! -f "${WORLD}" ]; then
    echo "ERROR: World file not found: ${WORLD}"
    exit 1
fi

echo "══════════════════════════════════════════════════════"
echo " Gazebo Harmonic — UxS Hackathon"
echo ""
echo "  World: $(basename "${WORLD}")"
echo ""
echo "  Next: run make sitl in another terminal"
echo "══════════════════════════════════════════════════════"
echo ""

# GZ_HEADLESS=1 runs the server only (no 3D window), which saves CPU/GPU.
exec gz sim -v4 -r ${GZ_HEADLESS:+-s} "${WORLD}"
