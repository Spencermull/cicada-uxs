#!/usr/bin/env bash
#
# Generate the second drone's Gazebo model (Bravo) from the installed Alpha model.
#
# worlds/compound_ops.sdf includes model://iris_with_ardupilot_2: the same Iris, with
# its ArduPilot plugin on FDM port 9012 so it pairs with SITL instance 1
# (scripts/launch_sitl.sh copter 1). The model is generated rather than committed so
# it always matches the installed ardupilot_gazebo version.
#
# Usage: scripts/make_bravo_model.sh   (called by launch_gz.sh and install.sh)
#
set -euo pipefail

SIM_HOME="${CICADA_SIM_HOME:-${HOME}/.cicada-uxs}"
SRC="${SIM_HOME}/ardupilot_gazebo/models/iris_with_ardupilot"
DEST="${SIM_HOME}/models/iris_with_ardupilot_2"

if [ ! -f "${SRC}/model.sdf" ]; then
    echo "ERROR: ${SRC}/model.sdf not found. Run make install first." >&2
    exit 1
fi

# Regenerate when missing or older than the source model
if [ -f "${DEST}/model.sdf" ] && [ "${DEST}/model.sdf" -nt "${SRC}/model.sdf" ]; then
    exit 0
fi

mkdir -p "${DEST}"
sed -e 's|<model name="iris_with_ardupilot">|<model name="iris_with_ardupilot_2">|' \
    -e 's|<fdm_port_in>9002</fdm_port_in>|<fdm_port_in>9012</fdm_port_in>|' \
    "${SRC}/model.sdf" > "${DEST}/model.sdf"
sed -e 's|<name>Iris with ArduPilot</name>|<name>Iris with ArduPilot 2 (Bravo)</name>|' \
    "${SRC}/model.config" > "${DEST}/model.config"

# Fail loudly if the source format changed and a substitution didn't apply
grep -q '<model name="iris_with_ardupilot_2">' "${DEST}/model.sdf" &&
    grep -q '<fdm_port_in>9012</fdm_port_in>' "${DEST}/model.sdf" || {
    echo "ERROR: could not generate ${DEST}: source model format changed" >&2
    rm -rf "${DEST}"
    exit 1
}

echo "[OK]    Generated Bravo model: ${DEST}"
