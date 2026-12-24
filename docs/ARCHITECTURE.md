# Movet System Architecture

```text
Automatic Gate / Garage Board (FAAC, Came, Nice, BFT, Hörmann, Somfy)
  ├─ 12-24V AC/DC Acc. Rail ──► [MB6S + TPS560430 Buck] ──► 3.3V Digital
  ├─ OPEN / START (Dry NO)  ◄── [TLP241A PhotoMOS NO]   ◄── GPIO4 (OPEN_FULL_DRV)
  ├─ PEDESTRIAN   (Dry NO)  ◄── [TLP241A PhotoMOS NO]   ◄── GPIO5 (OPEN_PED_DRV)
  ├─ LIMIT_CLOSED (Reed)    ──► [LTV-814S Optocoupler]  ──► GPIO2 (LIMIT_CLOSED_N)
  └─ LIMIT_OPEN   (Reed)    ──► [LTV-814S Optocoupler]  ──► GPIO3 (LIMIT_OPEN_N)
                                       │
                                [ESP32-C6-MINI-1]
                                 Wi-Fi only (btStop)
                                /                 \
           LAN HTTP + mDNS + Bearer              WSS TLS (443)
              (_movet._tcp.local.)                     │
                      │                         [movet-cloud (Go)]
               [Home Assistant]                + Embedded Mobile PWA
```

## Core Firmware State Machine (`movet_gate`)

1. **Real Position Tracking (`GatePosition`)**:
   - `closed`: `LIMIT_CLOSED` reed is active (and `LIMIT_OPEN` inactive).
   - `open`: `LIMIT_OPEN` reed is active (and `LIMIT_CLOSED` inactive).
   - `opening` / `closing`: Active motion started by a command or external remote (leaving an endstop).
   - `stopped`: Gate is between endstops after a stop or partial pedestrian opening.
   - `fault`: Travel exceeded `max_travel_s` (default `35 s`) without reaching the target endstop, or both endstops report active simultaneously (wiring/sensor short). Cleared via `clear_fault` or reaching a valid endstop.
2. **Idempotent Smart Open / Close**:
   - `open_gate()`: Pulses `OPEN_FULL` only if the gate is not already `open` or `opening`.
   - `close_gate()`: Pulses `OPEN_FULL` only if the gate is not already `closed` or `closing`.
   - `trigger_full()`: Always sends a step-by-step full toggle pulse (respecting cooldown).
   - `trigger_pedestrian()`: Sends a pedestrian partial-open pulse on `OPEN_PED` (respecting cooldown).
3. **Pulse Safety & Cooldown**:
   - Command pulse width is strictly clamped to `[200, 2000]` ms (default `500 ms`).
   - Enforces a minimum `1000 ms` cooldown between command pulses to prevent double-triggering step-by-step gate boards.
4. **Open-Too-Long Alert (`auto_close_s`)**:
   - When `auto_close_s > 0` (e.g. `300 s`), tracks how long the gate has remained non-closed and raises `open_too_long = true` in telemetry so Home Assistant or the PWA can alert the user (without blindly auto-closing an unattended gate).

## Local HTTP API (Port 80, Bearer Auth on Commands)

- `GET /api/v1/state` — Returns JSON state (`device_id`, `position`, `limit_closed`, `limit_open`, `pulse_full_active`, `pulse_ped_active`, `pulse_ms`, `max_travel_s`, `auto_close_s`, `open_too_long`, `fault`, `cycle_count`, `uptime_s`).
- `POST /api/v1/command` — Requires `Authorization: Bearer <token>`. Accepts any subset of:
  - `{"action": "open"}` / `{"action": "close"}` / `{"action": "stop"}` / `{"action": "toggle_full"}` / `{"action": "pedestrian"}` / `{"action": "clear_fault"}`
  - `{"pulse_ms": 500}`
  - `{"max_travel_s": 35}`
  - `{"auto_close_s": 300}`
