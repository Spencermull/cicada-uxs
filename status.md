# cicada-uxs Status

Voice-controlled flight autonomy for small drones flying recon missions in simulation (ArduPilot SITL + Gazebo Harmonic). Started as a hackathon entry; being developed into a low-latency, safety-focused system with a C++ vehicle link (`cicada/`).
Code: `~/cicada-uxs` in WSL Ubuntu-22.04 (`/home/userspenc/cicada-uxs`; from Windows `\\wsl.localhost\Ubuntu-22.04\home\userspenc\cicada-uxs`) · Repo: https://github.com/Spencermull/cicada-uxs · Task list: `queue.json` · Design: `docs/DESIGN.md`

## Build & run
Linux only; on Windows everything runs in WSL2 (Ubuntu 22.04). From the repo root:
```
make deps        # once: g++, cmake, libzmq, valgrind, gdb (sudo)
make build       # GoogleTest + nlohmann/json downloaded on first configure (needs network once)
make test        # GoogleTest via ctest
make valgrind    # tests under valgrind memcheck
make help        # every target, including the simulator ones
```
VS Code: `code ~/cicada-uxs` from Ubuntu; Ctrl+Shift+B builds, Terminal → Run Task for test / valgrind / run / clean.
Simulator: `make install` once (installs into `~/.cicada-uxs`, separate from the repo), then `make gazebo` (or `make gazebo-headless`), `make sitl`, `make fly` / `make app` in three terminals.

## Design (agreed 2026-12-21)
Full write-up with reasons: `docs/DESIGN.md`. In short:
- **Scope:** recon missions only, no weapons. Priorities: limited mistakes, then latency, then running on a CPU-only PC.
- **Voice:** push-to-talk; Vosk constrained to a pilot-phraseology grammar as the main path; faster-whisper fallback whose results always need read-back + "affirm"; no LLM for now. Fully open-source and offline.
- **Phraseology:** callsign first ("Alpha, …"), digit-by-digit numbers, Canadian conventions: altitude in feet AGL, horizontal distance in metres. "All units" only with "abort".
- **Airspace:** operating area = compound wall + 50 m (x −110..107, y −87..87), the two no-go zones, ceiling 400 ft (122 m) AGL. Checked in Python and enforced again in cicada.

## cicada architecture (reconstructed 2026-12-21, confirm)
A native C++ vehicle-link daemon that takes the MAVLink work out of the Python backend. Python keeps voice, parsing, validation and pathfinding; cicada owns the real-time link.
```
ArduPilot SITL ──MAVLink/UDP multicast──► cicada ──ZeroMQ (JSON)──► Python backend (Flask) ──► UI
               ◄──MAVLink commands──────        ◄──ZeroMQ commands──
```
| Header | Role | Python code it replaces |
|---|---|---|
| `udp_socket.hpp` | POSIX UDP socket, SITL multicast join | (pymavlink's connection) |
| `mavlink_parser.hpp` | MAVLink decode | `DroneController._telemetry_loop` |
| `telemetry_store.hpp` | Thread-safe latest `VehicleStates` per vehicle | `get_position`, `get_state` |
| `zmq_bridge.hpp` | Publishes telemetry snapshots as JSON | `/api/telemetry` source |
| `command_receiver.hpp` | JSON commands in, MAVLink commands out | `takeoff`, `goto_location`, `land` |
| `watchdog.hpp` | Heartbeat timeout per vehicle, link-loss failsafe | `is_connected` |

## Phase Progress
| Phase | Status | Done |
|-------|--------|------|
| Infrastructure analysis | Complete | 2026-12-21 |
| Design decisions D1–D15 | Complete | 2026-12-21 |
| Repo layout repair (scripts/, Makefile, docs) | Complete | 2026-12-21 |
| Simulator in `~/.cicada-uxs`, demo flight end to end (task-009) | Complete (headless; libportaudio2 still missing, task-027) | 2026-12-21 |
| cicada: POSIX sockets, parser, CMake, GoogleTest, valgrind | Complete (12/12 tests, 0 warnings, valgrind clean) | 2026-12-21 |
| Latency baseline (task-011) | Pending | — |
| cicada: telemetry decode, send path, geofence (task-012..014) | Pending | — |
| Voice redesign: grammar, Vosk, fallback, responses (task-015..019) | Pending | — |
| Frontend wiring (task-021) | Pending | — |
| CI (task-022) | Pending | — |

## Remaining Tasks
See `queue.json` for details. Next up:
1. task-027: `sudo apt install libportaudio2` in WSL; task-028: fix the backend's arming hang.
2. task-011: latency baseline.
3. task-010: decide the pymavlink replacement plan and the ZeroMQ contract.
4. task-012 / task-013: cicada telemetry decode and send path.

## Notes
- MAVLink headers are included as SYSTEM includes, so their warnings don't hide ours.
- Each `MavLinkParser` has its own framing buffers (`mavlink_frame_char_buffer`), so parsers for different vehicles or tests never share state.
- `UdpSocket` uses `SO_REUSEADDR`: cicada and the pymavlink scripts can listen on port 14550 at the same time.
- The working copy is in the WSL filesystem (`~/cicada-uxs`) since 2026-12-21; building from `/mnt/c` also works but is much slower.

## Known risks & incomplete logic (2026-12-21)
- `VehicleStates` contains a `std::mutex`, so it can't be copied or moved; snapshots need a different design (task-012).
- cicada can't send yet: the socket only receives (task-013).
- `libportaudio2` isn't installed in WSL yet, so `voice_input` and `make app` fail to import (task-027).
- The backend's `takeoff()` hangs, holding its lock, if arming is refused (task-028).
- Plain C++ IntelliSense in Windows VS Code can't see Linux headers; use the WSL extension for clean IntelliSense.
- The frontend can't reach the backend until task-021.

## Decision Log
| Date | Decision |
|------|----------|
| 2026-12-21 | cicada is Linux-native, run through WSL2; POSIX sockets, no Winsock |
| 2026-12-21 | Recon missions only; weapons features to be removed (D1) |
| 2026-12-21 | Pilot phraseology, grammar-first recognition with Vosk, Whisper fallback always confirmed, no LLM for now (D2–D6) |
| 2026-12-21 | Free, open-source, offline stack; CPU only (D7, D9) |
| 2026-12-21 | Canadian conventions: feet AGL, metres horizontal; 400 ft ceiling from CAR Part IX (D10, D11) |
| 2026-12-21 | "All units" only with abort; contacts in recon reports; append queue with "cancel route" override (D12–D14) |
| 2026-12-21 | Operating area = compound + 50 m (D15) |
| 2026-12-21 | Build with make + CMake in WSL2, GoogleTest via FetchContent, valgrind memcheck; VS Code tasks call `wsl make` |
| 2026-12-21 | Task tracking in `queue.json` + `status.md` + `HANDOFF.md`, same format as Battle_sim |
| 2026-12-21 | Simulator build output (ArduPilot, Gazebo plugin, venv) lives in `~/.cicada-uxs` in the WSL filesystem, not the repo; Bravo's model is generated from Alpha's |
| 2026-12-21 | Working copy moved from OneDrive to `~/cicada-uxs` in WSL; development in WSL VS Code |
