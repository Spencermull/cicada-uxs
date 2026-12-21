#!/usr/bin/env bash
#
# Launch ArduPilot SITL and connect to the running Gazebo instance.
# Run launch_gz.sh FIRST in another terminal.
#
# Usage:
#   scripts/launch_sitl.sh               # ArduCopter instance 0 (Alpha)
#   scripts/launch_sitl.sh copter        # ArduCopter instance 0 (Alpha)
#   scripts/launch_sitl.sh copter 1      # ArduCopter instance 1 (Bravo, ports 9012/9013)
#   scripts/launch_sitl.sh rover         # ArduRover instance 0
#
set -euo pipefail

# Scripts live in scripts/; source paths (worlds/, mavsdk-app/) resolve from the repo root.
# Heavy build output (ArduPilot, Gazebo plugin, venv) goes in SIM_HOME inside the Linux
# filesystem, so it stays off OneDrive and /mnt/c. Override with CICADA_SIM_HOME.
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SIM_HOME="${CICADA_SIM_HOME:-${HOME}/.cicada-uxs}"
ARDUPILOT_DIR="${SIM_HOME}/ardupilot"
GZ_PLUGIN_DIR="${SIM_HOME}/ardupilot_gazebo"
VEHICLE="${1:-copter}"
INSTANCE="${2:-0}"

# Set up Gazebo resource paths
export GZ_VERSION=harmonic
export GZ_SIM_RESOURCE_PATH="${REPO_ROOT}/worlds:${SIM_HOME}/models:${GZ_PLUGIN_DIR}/models:${GZ_PLUGIN_DIR}/worlds:${GZ_SIM_RESOURCE_PATH:-}"
export GZ_SIM_SYSTEM_PLUGIN_PATH="${GZ_PLUGIN_DIR}/build:${GZ_SIM_SYSTEM_PLUGIN_PATH:-}"

# Resolve vehicle type and frame
case "${VEHICLE}" in
    copter|quad|multirotor)
        VEHICLE_TYPE="ArduCopter"
        FRAME="gazebo-iris"
        ;;
    rover|ugv|ground)
        VEHICLE_TYPE="Rover"
        FRAME="gazebo-rover"
        ;;
    *)
        echo "Unknown vehicle: ${VEHICLE}"
        echo "Usage: scripts/launch_sitl.sh [copter|rover]"
        exit 1
        ;;
esac

# Check sim_vehicle.py is available
SIM_VEHICLE="${ARDUPILOT_DIR}/Tools/autotest/sim_vehicle.py"
if [ ! -f "${SIM_VEHICLE}" ]; then
    echo "ERROR: sim_vehicle.py not found at ${SIM_VEHICLE}"
    echo "Run make install first."
    exit 1
fi

echo "══════════════════════════════════════════════════════"
echo " ArduPilot SITL — ${VEHICLE_TYPE} (instance ${INSTANCE})"
echo ""
echo "  Frame:    ${FRAME}"
echo "  Model:    JSON (Gazebo physics backend)"
echo "  Instance: ${INSTANCE}  (sysid=$((INSTANCE + 1)), FDM port=$((9002 + INSTANCE * 10)))"
echo ""
echo "  Connect (multiple clients OK):"
echo "    mavutil.mavlink_connection('mcast:')"
echo "══════════════════════════════════════════════════════"
echo ""

# Launch SITL via sim_vehicle.py
#   --mcast: UDP multicast on 239.255.145.50:14550 (unlimited clients)
#   -I N:    instance index N — sets sysid=N+1 and FDM ports 9002+N*10/9003+N*10
exec "${SIM_VEHICLE}" \
    -v "${VEHICLE_TYPE}" \
    -f "${FRAME}" \
    --model JSON \
    --no-rebuild \
    -l 32.990,-106.975,1400,0 \
    --no-mavproxy \
    --mcast \
    -I "${INSTANCE}"
