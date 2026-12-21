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

# Scripts live in scripts/; source paths (worlds/, mavsdk-app/) resolve from the repo root.
# Heavy build output (ArduPilot, Gazebo plugin, venv) goes in SIM_HOME inside the Linux
# filesystem, so it stays off OneDrive and /mnt/c. Override with CICADA_SIM_HOME.
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SIM_HOME="${CICADA_SIM_HOME:-${HOME}/.cicada-uxs}"
GZ_PLUGIN_DIR="${SIM_HOME}/ardupilot_gazebo"
WORLD="${1:-${REPO_ROOT}/worlds/compound_ops.sdf}"

# Set up Gazebo resource paths
export GZ_SIM_RESOURCE_PATH="${REPO_ROOT}/worlds:${SIM_HOME}/models:${GZ_PLUGIN_DIR}/models:${GZ_PLUGIN_DIR}/worlds:${GZ_SIM_RESOURCE_PATH:-}"
export GZ_SIM_SYSTEM_PLUGIN_PATH="${GZ_PLUGIN_DIR}/build:${GZ_SIM_SYSTEM_PLUGIN_PATH:-}"

# The compound world includes a second drone (Bravo); generate its model if needed
"${REPO_ROOT}/scripts/make_bravo_model.sh"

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
