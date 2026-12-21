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

```bash
git clone --recurse-submodules https://github.com/Spencermull/cicada-uxs.git
cd cicada-uxs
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

### Working from Windows VS Code

The tasks call plain `wsl`, which opens your **default** WSL distro. Make sure that's Ubuntu (Docker Desktop can take over as default):

```powershell
wsl -l -v                          # the default is marked *
wsl --set-default Ubuntu-22.04
```

Open the repo folder in VS Code as usual. The tasks in `.vscode/tasks.json` run each make target inside WSL2:

- **Ctrl+Shift+B**: build
- **Terminal → Run Task…**: test, valgrind, run, clean, install build deps

From any Windows terminal you can also run `wsl make test` in the repo folder.

For full C++ IntelliSense (Linux headers such as `<sys/socket.h>`), use the recommended **WSL** extension and choose *Reopen Folder in WSL*; the same tasks work there.

### Run the simulation

```bash
make install     # once, 15–20 min: ArduPilot SITL, Gazebo Harmonic, Python venv (into ~/.cicada-uxs)

make gazebo      # terminal 1 (or: make gazebo-headless, no 3D window)
make sitl        # terminal 2: wait for "EKF3 IMU0 is using GPS"
make fly         # terminal 3: demo flight (retries arming until ArduPilot's pre-arm checks pass)
make app         # or: the backend on http://localhost:5000
```

The heavy simulator files (ArduPilot, the Gazebo plugin, the venv; several GB) live in `~/.cicada-uxs` inside WSL, not in the repo folder, so the repo can stay on a Windows drive or OneDrive. Override with `CICADA_SIM_HOME=/some/path`. The second drone's model (Bravo) is generated there from the installed Alpha model by `scripts/make_bravo_model.sh`.

## Configuration

Copy `.env.example` to `.env` and fill in values as needed.
