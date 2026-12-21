# cicada-uxs — run every target inside Ubuntu (native or WSL2).
# From Windows:  wsl make build   (or use the VS Code tasks: Ctrl+Shift+B)

ifeq ($(OS),Windows_NT)
$(error This Makefile runs inside WSL2/Linux. From Windows use:  wsl make $(MAKECMDGOALS))
endif

.DEFAULT_GOAL := help
MAKEFLAGS += --no-print-directory

# ── cicada (C++) settings ────────────────────────────────────
CICADA_DIR  := cicada
BUILD_DIR   ?= build/cicada
BUILD_TYPE  ?= Debug
JOBS        ?= $(shell nproc)
SUBMODULE_MARKER := $(CICADA_DIR)/third_party/mavlink/ardupilotmega/mavlink.h

# ── Simulator install location ───────────────────────────────
# ArduPilot, the Gazebo plugin and the venv live in the Linux filesystem, off OneDrive.
# Must match SIM_HOME in scripts/*.sh.
CICADA_SIM_HOME ?= $(HOME)/.cicada-uxs
export CICADA_SIM_HOME
VENV := . $(CICADA_SIM_HOME)/venv/bin/activate

VALGRIND_FLAGS := --leak-check=full --show-leak-kinds=definite,indirect \
                  --track-origins=yes --error-exitcode=1

.PHONY: help deps configure build test valgrind run clean rebuild \
        install gazebo gazebo-headless sitl sitl-bravo sitl-rover \
        fly rover telemetry app score clean-sim

help: ## Show this help
	@awk 'BEGIN {FS = ":.*## "} /^[a-zA-Z_-]+:.*## / {printf "  \033[36m%-16s\033[0m %s\n", $$1, $$2}' $(MAKEFILE_LIST)

# ── cicada: build and test ───────────────────────────────────

deps: ## Install the C++ toolchain (g++, cmake, libzmq, valgrind)
	scripts/setup_dev.sh

$(SUBMODULE_MARKER):
	git submodule update --init --recursive

configure: $(SUBMODULE_MARKER) ## Configure the CMake build
	cmake -S $(CICADA_DIR) -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
	      -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

build: configure ## Build cicada and its tests
	cmake --build $(BUILD_DIR) -j $(JOBS)

test: build ## Run the unit tests (GoogleTest)
	ctest --test-dir $(BUILD_DIR) --output-on-failure

valgrind: build ## Run the unit tests under valgrind memcheck
	valgrind $(VALGRIND_FLAGS) $(BUILD_DIR)/tests/cicada_tests

run: build ## Run the cicada executable
	$(BUILD_DIR)/cicada

clean: ## Delete the cicada build directory
	rm -rf $(BUILD_DIR)

rebuild: clean build ## Clean, then build

# ── Simulation setup ─────────────────────────────────────────

install: ## Install ArduPilot SITL, Gazebo and the venv (into ~/.cicada-uxs)
	scripts/install.sh

# ── Launch (each in its own terminal) ────────────────────────

gazebo: ## Terminal 1: Gazebo with the compound world
	scripts/launch_gz.sh

gazebo-headless: ## Gazebo server only, no 3D window (saves CPU)
	GZ_HEADLESS=1 scripts/launch_gz.sh

sitl: ## Terminal 2: ArduCopter SITL, instance 0 (Alpha)
	scripts/launch_sitl.sh copter 0

sitl-bravo: ## ArduCopter SITL, instance 1 (Bravo)
	scripts/launch_sitl.sh copter 1

sitl-rover: ## ArduRover SITL
	scripts/launch_sitl.sh rover

# ── Python apps (third terminal) ─────────────────────────────

fly: ## Demo flight
	$(VENV) && python mavsdk-app/src/demo_flight.py

rover: ## Demo rover drive
	$(VENV) && python mavsdk-app/src/demo_rover.py

telemetry: ## Print live telemetry
	$(VENV) && python mavsdk-app/src/telemetry_monitor.py

app: ## Flask backend on http://localhost:5000
	$(VENV) && python mavsdk-app/src/app.py

score: ## Run the scorer: make score TEAM=YourTeam
	@test -n "$(TEAM)" || (echo "Usage: make score TEAM=YourTeam" && exit 1)
	$(VENV) && python challenge/scorer.py --team "$(TEAM)"

clean-sim: ## Delete ArduPilot, the Gazebo plugin and the venv
	rm -rf $(CICADA_SIM_HOME)/ardupilot $(CICADA_SIM_HOME)/ardupilot_gazebo $(CICADA_SIM_HOME)/venv
	@echo "Cleaned. Run 'make install' to set up again."
