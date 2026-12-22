# cicada-uxs

Voice-controlled flight autonomy for small drones flying recon missions in simulation (ArduPilot SITL + Gazebo Harmonic). Operators use standard pilot radio phraseology; the system parses, validates and executes commands, rejects unsafe ones, and reads back what it's doing.

Started as a hackathon entry, now being developed into a low-latency, safety-focused system. See [docs/DESIGN.md](docs/DESIGN.md) for the design and its decisions.

## Components

| Folder | What it is | Language |
|---|---|---|
| `cicada/` | Real-time vehicle link: MAVLink telemetry and commands, watchdog, geofence | C++23 |
| `mavsdk-app/` | Backend: command parsing, validation, pathfinding, Flask API | Python |
| `voice_input/` | Push-to-talk recording and speech-to-text | Python |
| `voice-driven-uxs-frontend/` | Operator UI | Next.js / TypeScript |
| `challenge/` | Mission scoring and compound configuration | Python |
| `worlds/` | Gazebo compound world | SDF |
| `scripts/` | Setup and launch scripts (called by `make`) | Bash |

## Platform

Linux. On Windows, everything runs inside **WSL2** (Ubuntu 22.04): see [docs/windows_setup.md](docs/windows_setup.md).

## Getting started

In Ubuntu (WSL2), clone into the Linux filesystem, not `/mnt/c`, which is much slower:

```bash
git clone --recurse-submodules https://github.com/Spencermull/cicada-uxs.git ~/cicada-uxs
cd ~/cicada-uxs
make help        # list every command
```

### Build and test cicada (C++)

```bash
make deps        # once: g++, cmake, libzmq, valgrind (uses sudo)
make build       # configure + build (GoogleTest and nlohmann/json are downloaded automatically)
make test        # run the unit tests
make valgrind    # run the unit tests under valgrind memcheck
make run         # run the cicada executable
make clean       # delete build/cicada
```

Options: `make build BUILD_TYPE=Release`, `make build BUILD_DIR=/some/other/dir`.

### VS Code (WSL)

From Ubuntu, run `code ~/cicada-uxs`, or in VS Code use *WSL: Open Folder in WSL*. Install the recommended C/C++ and CMake Tools extensions in WSL when prompted.

- **Ctrl+Shift+B**: build
- **Terminal → Run Task…**: test, valgrind, run, clean, install build deps

IntelliSense reads `build/cicada/compile_commands.json`, so build once to get Linux headers such as `<sys/socket.h>` resolved.

**Repo on a Windows drive instead?** The same tasks work from Windows VS Code: each one calls `wsl make <target>`. Plain `wsl` opens your default distro, so make that Ubuntu (`wsl --set-default Ubuntu-22.04`). Builds through `/mnt/c` are slower, and IntelliSense can't see Linux headers.

### Run the simulation

```bash
make install     # once, 15–20 min: ArduPilot SITL, Gazebo Harmonic, Python venv (into ~/.cicada-uxs)

make gazebo      # terminal 1 (or: make gazebo-headless, no 3D window)
make sitl        # terminal 2: wait for "EKF3 IMU0 is using GPS"
make fly         # terminal 3: demo flight (retries arming until ArduPilot's pre-arm checks pass)
make app         # or: the backend on http://localhost:5000
```

The heavy simulator files (ArduPilot, the Gazebo plugin, the venv; several GB) live in `~/.cicada-uxs` inside WSL, separate from the repo folder (which also lets a repo on a Windows drive work). Override with `CICADA_SIM_HOME=/some/path`. The second drone's model (Bravo) is generated there from the installed Alpha model by `scripts/make_bravo_model.sh`.

## Configuration

Copy `.env.example` to `.env` and fill in values as needed.
