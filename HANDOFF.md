# Handoff — 2026-12-21

Where the project stands, for picking it up on another machine. Task list: `queue.json`.
Phases, build commands and decision log: `status.md`. Design and its reasons: `docs/DESIGN.md`.

## Set up a new machine
1. Windows: install WSL2 with Ubuntu 22.04 (`wsl --install -d Ubuntu-22.04`, details in `docs/windows_setup.md`).
   Make it the default distro: `wsl --set-default Ubuntu-22.04` (Docker Desktop can take over as default).
2. In Ubuntu, clone into the Linux filesystem (not `/mnt/c`), with submodules (MAVLink, cppzmq):
   ```
   git clone --recurse-submodules https://github.com/Spencermull/cicada-uxs.git ~/cicada-uxs
   cd ~/cicada-uxs
   ```
   Already cloned without them? `git submodule update --init --recursive` (`make build` also does this).
3. In Ubuntu, from the repo root:
   ```
   make deps     # g++, cmake, pkg-config, libzmq3-dev, valgrind, gdb (sudo)
   make test     # first configure downloads GoogleTest 1.15.2 and nlohmann/json 3.11.3 (network once)
   make valgrind
   ```
   Expected: 12/12 tests pass, valgrind "ERROR SUMMARY: 0 errors", no warnings from project code.
4. Simulator (optional, 15–20 min, sudo): `make install` installs into `~/.cicada-uxs` (override with `CICADA_SIM_HOME`),
   then `make gazebo`, `make sitl`, `make fly` in three terminals. Expected: the demo arms (after ArduPilot's warm-up),
   takes off to 10 m, flies a square and lands.
5. Python backend secrets: copy `.env.example` to `.env` and fill in values.
6. VS Code: `code ~/cicada-uxs` from Ubuntu (or *WSL: Open Folder in WSL*). Ctrl+Shift+B builds; install the
   C/C++ and CMake Tools extensions in WSL when prompted.

## Current state
Working copy: `~/cicada-uxs` in WSL (Ubuntu-22.04). Everything is on `main` (PR #1 and PR #2 merged).
The old Windows copy in OneDrive is no longer used.

**Done 2026-12-21** (task-001..009, task-025):
- Design agreed and written up (`docs/DESIGN.md`, decisions D1–D15).
- Layout repaired after the hackathon reorganization: scripts in `scripts/` resolve paths from the repo root;
  Makefile rewritten; one root `requirements.txt`; hackathon docs archived in `docs/hackathon/`.
- `.gitattributes` forces LF: Git on Windows was checking out CRLF, which breaks scripts and Makefiles in WSL.
- cicada: POSIX `UdpSocket` (multicast join, shared port, move-only, timeout), per-parser MAVLink framing state,
  CMake with FetchContent, 12 GoogleTest tests, valgrind target; split into `include/` declarations and `src/` implementations.
- Simulator build output lives in `~/.cicada-uxs`; the Bravo model is generated; the demo flight works end to end.

**Not done yet:** libportaudio2 (task-027), backend arming hang (task-028), latency baseline (task-011), cicada telemetry decode, send path
and geofence (task-012..014), voice redesign (task-015..019), frontend wiring (task-021), CI (task-022).

## Next
1. task-027 / task-028: libportaudio2, then fix the backend's arming hang.
2. task-011: latency baseline before any optimization.
3. task-010: decide the pymavlink replacement plan and ZeroMQ contract, then task-012 / task-013.

## Open questions
- Main UI: Flask `static/` page or the Next.js app? (blocks task-021)
- Queue length limit per vehicle (proposal: 8; blocks task-019).
- Does cicada fully replace pymavlink, staged with a fallback switch? (task-010)

## Testing notes
- `make test` runs everything through ctest; `make valgrind` runs the same binary under memcheck with
  `--error-exitcode=1`, so leaks fail the target.
- The multicast test skips itself (GTEST_SKIP) on machines with no multicast route.
- Parser tests use `feed()` with bytes from `mavlink_msg_heartbeat_pack`, so no simulator or network is needed.
