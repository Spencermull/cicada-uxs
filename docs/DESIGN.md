# cicada-uxs — Design

Status: draft. Last updated 2026-12-21.

## 1. Goal

Voice-controlled flight autonomy for small drones flying **recon missions** in simulation (ArduPilot SITL + Gazebo).

Design priorities, in order:

1. **Limited mistakes.** The system must never execute a command the operator didn't give. When unsure, it asks instead of guessing.
2. **Low latency.** Measured end to end, from the end of speech to the vehicle reacting.
3. **Runs on modest hardware.** CPU only, no GPU, fully offline, free and open source.

Scope: flying recon only. No weapons or payload actions.

## 2. Decisions

| # | Decision | Reasoning |
|---|---|---|
| D1 | Recon missions only; remove `fire_missile` and engagement commands | Narrower scope, simpler safety case, appropriate for a public portfolio project |
| D2 | Real-world pilot radio phraseology | Fixed, unambiguous vocabulary designed for noisy radio; operators already trained in it |
| D3 | Grammar-constrained speech recognition (Vosk) as the primary path | Can only output valid commands; fast on CPU; offline. Same approach as fielded cockpit voice systems |
| D4 | Fallback: faster-whisper (`base.en`, int8). Fallback results always require read-back and "confirm" | Tolerates off-grammar speech without letting it act unchecked |
| D5 | No LLM for now; the fallback sits behind an interface so a local model can be added later | An LLM would be the slowest part on CPU, and its errors are hard to predict |
| D6 | Push-to-talk marks the start and end of each transmission | Never acts on overheard speech; no need to say "over" |
| D7 | Fully open-source, offline stack | No cost, no network dependency |
| D8 | Linux-native, run through WSL2 | Matches the simulator stack |
| D9 | Gazebo can run headless (`gz sim -s`); the web map shows vehicle positions | Saves CPU on machines without a GPU |
| D10 | Follow Canadian aviation conventions (Transport Canada / NAV CANADA): altitude in feet AGL, horizontal distance in metres, headings in degrees | Matches how Canadian pilots and drone operators actually talk; gives the units a real standard to point to |
| D11 | Default ceiling of 400 ft (122 m) AGL, enforced by cicada | The altitude limit for basic drone operations under the Canadian Aviation Regulations, Part IX |
| D12 | "All units" is accepted only with "abort" (for now) | Prevents sending several drones to the same point; a fleet-wide stop is the one group command that's always safe |
| D13 | Recon and status reports include contacts observed (from `iff_contacts.json`) | Reporting what was seen is the point of a recon mission |
| D14 | New instructions are added to the queue; "cancel route" replaces it | Lets the operator build a route over several transmissions while keeping an explicit override |
| D15 | Operating area = compound wall + 50 m margin, enforced in Python and cicada | The original code had no outer boundary; 50 m leaves room for perimeter recon and tower orbits |

## 3. Phraseology

### 3.1 Transmission format

```
<callsign>, <instruction>[, then <instruction>]...
```

- **Callsigns:** `alpha`, `bravo`, `all units`. Every transmission must start with one, or it's ignored. `all units` is only valid with "abort" (D12); anything else gets "unable".
- **Numbers are spoken digit by digit**, pilot style: "two zero" = 20, "one five zero" = 150. "Niner" is accepted for 9. "Hundred" and "thousand" are accepted ("one hundred", "one thousand five hundred").
- **Altitude** is in **feet** above the launch point (AGL), with no unit spoken: "climb and maintain one hundred" = 100 ft. Converted to metres internally (MAVLink and the simulator use metres).
- **Horizontal distance** is in **metres**: "fly heading zero niner zero for two hundred" = 200 m.
- **Headings** are three digits, in degrees: "heading zero niner zero".
- **Altitude limit:** anything above 400 ft AGL is answered "unable, above ceiling" (D11).

### 3.2 Instructions

| Instruction | Example | Action |
|---|---|---|
| Takeoff | "Alpha, cleared for takeoff, climb and maintain one hundred" | arm, take off to 100 ft |
| Climb / descend | "Alpha, climb and maintain two hundred" / "descend and maintain five zero" | change altitude |
| Proceed direct | "Alpha, proceed direct northwest tower" | go to location at current altitude |
| Proceed direct + altitude | "Alpha, proceed direct fuel depot, maintain one five zero" | go to location at 150 ft |
| Fly heading | "Bravo, fly heading zero niner zero for two hundred" | move 200 m on heading 090 |
| Orbit | "Alpha, orbit comms tower, radius five zero" | circle the location at 50 m radius |
| Hold | "Alpha, hold position" | hover in place |
| Recon | "Alpha, recon west gate" | proceed, orbit once, report position, time on station and contacts observed |
| Identify | "Alpha, identify Ghost-7" | look up the contact and report |
| Report status | "Alpha, say status" / "say position" / "say altitude" | spoken status report, including contacts observed so far |
| Return to base | "Alpha, RTB" / "return to base" | fly to the landing pad and land |
| Land | "Alpha, land" / "cleared to land" | land at the current position |
| **Abort** | "Alpha, abort" / "all units, abort" | stop and hover immediately, clear the queue; skips the queue; never needs confirmation |
| Disregard | "Alpha, disregard" | drop the most recent transmission (pending read-back or last queued instructions) |
| Cancel route | "Alpha, cancel route" | clear the queue, finish nothing further, hold position |
| Override | "Alpha, cancel route, proceed direct comms tower" | replace the whole queue with the new instructions |
| Confirm | "affirm" / "confirm" | approve a pending read-back |
| Reject | "negative" | reject a pending read-back |

Sequences use "then": "Alpha, proceed direct west gate, then comms tower, then RTB".

**Queue rules (D14):** each new transmission is appended to that vehicle's queue. "Cancel route" clears it; "cancel route, <instructions>" replaces it; "abort" stops the current instruction and clears it.

### 3.3 Vehicle responses (spoken read-back)

| Situation | Response |
|---|---|
| Accepted (grammar path) | short read-back: "Alpha, climbing two hundred" |
| Needs confirmation (fallback path) | full read-back + "confirm?": "Alpha, proceed direct comms tower, confirm?" |
| Low recognition confidence | "Alpha, say again" |
| Valid phrasing but unsafe or impossible | "Alpha, unable, [reason]" (for example "unable, outside operating area", "unable, above ceiling") |
| Arrived | "Alpha, on station northwest tower" |
| Link lost (watchdog) | "Alpha, lost link, holding" |

### 3.4 Locations

The compound locations in `intent_parser.py`, each with one canonical spoken name plus a few accepted aliases (for example "NW tower" for "northwest tower"). Aliases count as grammar entries, so every addition is deliberate.

## 4. Architecture

```
mic ─► push-to-talk ─► Vosk (grammar) ──ok──► command validator ─► cicada ─► SITL
                         │                          ▲          (C++, MAVLink)
                         └─low conf / no match─► faster-whisper ─► read-back + confirm
```

- **Python (`mavsdk-app/`, `voice_input/`):** speech recognition, grammar, validation, read-back, web UI.
- **cicada (C++):** the real-time vehicle link: MAVLink telemetry and commands, per-vehicle state, watchdog, final safety checks. It talks to Python over ZeroMQ with JSON messages.
- **Safety in depth:** Python validates against the mission rules; cicada separately enforces hard limits (geofence, altitude limits, link-loss failsafe) whatever Python sends.

### 4.1 Airspace limits

Coordinates are local ENU metres (x = east, y = north), origin at the world origin, as in `challenge/config.py`.

| Layer | Definition | Rule |
|---|---|---|
| Operating area | Compound wall (x −60 to +57, y −37 to +37) + 50 m margin → **x −110 to +107, y −87 to +87** (~217 m × 174 m) | Stay inside |
| No-go: fuel depot | Circle, centre (−27, −32), radius 10 m | No entry at any altitude |
| No-go: comms tower | Circle, centre (40, 30), radius 8 m | Entry only above 25 m (~82 ft) AGL |
| Ceiling | 400 ft (122 m) AGL | Stay below |

- No altitude floor beyond ground level: the west gate requires flight at about 3 m (~10 ft).
- The operating area is stored in config as a polygon, so it can take other shapes later.
- **Python** rejects commands whose destination or planned path leaves the area: "unable, outside operating area". The existing pathfinder keeps routing around no-go zones.
- **cicada** watches live position. If a vehicle is about to cross the boundary or the ceiling, it commands a hold and reports "Alpha, boundary, holding".

## 5. Latency budget (targets; to be measured)

| Stage | Target |
|---|---|
| End of push-to-talk → recognized command (Vosk) | < 300 ms |
| Parse + validate | < 10 ms |
| Python → cicada → MAVLink on the wire | < 10 ms |
| **End of speech → command sent** | **< 350 ms** |
| Fallback path (Whisper + confirmation) | ~2 s + operator response |

The first task is to instrument the current system and record a baseline.

## 6. Open questions

- ~~Q1. Meters or feet?~~ Resolved by D10: Canadian conventions. To verify against the source documents: the Transport Canada AIM (RAC section), NAV CANADA phraseology, and CAR Part IX.
- ~~Q2. "All units" scope~~ Resolved by D12: abort only, for now.
- ~~Q3. Recon report contents~~ Resolved by D13: includes contacts observed.
- ~~Q4. Queue behaviour~~ Resolved by D14: append, with "cancel route" to override. Still open: maximum queue length (proposal: 8 instructions per vehicle).
- ~~Q5. Geofence~~ Resolved by D15 and §4.1.
