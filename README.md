<h1 align="center">rootlock</h1>

<p align="center">
  Turn-based terminal cyber-defense game in standard C++20 — contain lateral movement, isolate compromised nodes, and balance availability against security.<br>
  It loads ASCII network topologies, computes deterministic shortest-path threat routing, and challenges the operator to survive intrusion waves without collapsing global SLA.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white" alt="C++20">
  <img src="https://img.shields.io/badge/Dependencies-Zero%20(STL%20only)-2EA44F" alt="Zero Dependencies">
  <img src="https://img.shields.io/badge/license-Apache--2.0-D22128" alt="Apache-2.0">
  <a href="https://github.com/0xBrdn/rootlock/actions/workflows/ci.yml"><img src="https://github.com/0xBrdn/rootlock/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
</p>

---

## Demo

### Perimeter Containment & Honeypot Lure
<p align="center">
  <img src="demo/containment.gif" alt="Deploying honeypots and dropping links to reroute threats">
</p>

### Server Patching & Exfiltration Response
<p align="center">
  <img src="demo/exfiltration.gif" alt="Purging an infected server and stopping an exfiltration payload">
</p>

---

## Quick Start

### Requirements
- C++20 compiler (`clang++` or `g++`)
- `make`
- ANSI-compatible terminal

### Build & Run
```bash
make build
./build/rootlock maps/01_perimeter_breach.map
```

### Run Tests (ASan + UBSan)
```bash
make test
```

---

## How It Works

Each turn grants **3 Action Points (AP)** before scheduled threat waves spawn and advance across the network grid:

1. **Operator Phase:** Spend AP to sever links, isolate compromised nodes, deploy honeypots, or patch active infections.
2. **Wave Spawn:** Scheduled threats enter through external gateways (`E`).
3. **Threat Routing:** Threats move 1 tile per turn using deterministic BFS pathfinding (`Up -> Right -> Down -> Left`).
4. **Infection & SLA:** Servers (`S`) infected for 2 consecutive turns spawn an `EXFIL` payload. Every isolated or degraded server reduces global **SLA** by `10%` per turn.
5. **Victory / Defeat:** Survive all turns with `SLA > 0%`. Losing the Vault (`V`), letting an `EXFIL` reach an Entry (`E`), or hitting `0%` SLA ends the run immediately.

---

## Grid & Entities

| Glyph | Role | Behavior |
| :---: | :--- | :--- |
| `#` | Wall | Impassable network boundary |
| `.` | Link | Active traversable network segment |
| `x` | Dropped Link | Severed by `drop`; blocks all movement |
| `E` | Entry | External gateway where attack waves spawn |
| `R` | Router | Internal transit node |
| `S` | Server | Maintains SLA when healthy and connected to `V` |
| `V` | Vault | Critical asset; any threat contact triggers defeat |
| `I` | Isolated | Node locked via `isolate`; blocks threats but drains `-10%` SLA/turn |
| `H` | Honeypot | Lures `SCANNER` threats within radius `3` and stalls them for `2` turns |
| `s` | Scanner | Targets nearest `S` or `V`; lured by `H` |
| `L` | Lateral | Targets nearest `V`; ignores `H` |
| `X` | Exfil | Spawns from infected `S` after 2 turns; rushes nearest `E` |

---

## Commands

| Command | Cost | Effect |
| :--- | :---: | :--- |
| `drop <x> <y>` | 1 AP | Toggle an active link (`.`) to dropped (`x`) or restore it |
| `isolate <x> <y>` | 1 AP | Toggle a Router (`R`) or Server (`S`) to Isolated (`I`) or restore it |
| `honeypot <x> <y>` | 2 AP | Place a lure (`H`) on an empty link (`.`) — max 2 active at once |
| `patch <x> <y>` | 2 AP | Purge threats on or adjacent to `(x, y)` and cure server infection |
| `pass` | 0 AP | End the operator phase immediately and resolve enemy movement |
| `quit` | — | Exit the session |

---

## Scenarios

| Map | Grid | Turns | Initial SLA | Tactical Focus |
| :--- | :---: | :---: | :---: | :--- |
| `maps/01_perimeter_breach.map` | 16x9 | 15 | 100% | Chokepoint link drops and honeypot lures |
| `maps/02_lateral_pivot.map` | 18x9 | 16 | 90% | Diamond routing branches and SLA vs. isolation trade-offs |
| `maps/03_zero_day_surge.map` | 20x9 | 18 | 100% | Multi-entry surge, server patching, and exfiltration containment |
