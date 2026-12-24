# Movet

**Open-hardware, local-first Wi-Fi retrofit module for automatic gates and garage doors.**

Part of the **Limen** home-retrofit family under Rinascimento Digitale, Movet (*moveo* · moves) brings real-position awareness, smart full/pedestrian control, and local Home Assistant integration to existing automatic gates and sectional garage doors (**FAAC, Came, Nice, BFT, Hörmann, Somfy**, and any motor board with dry-contact start/pedestrian inputs) using **one compact, galvanically isolated PCB** powered directly from the gate board's 12–24V AC/DC accessory rail.

Each Movet board works in **three modes** out of the box:
1. **Local / Home Assistant** — Zero cloud, zero MQTT broker required. Discovered automatically via mDNS (`_movet._tcp.local.`) with mandatory Bearer token authentication.
2. **Autonomous Open-Source Cloud** — Connects directly over TLS (port 443) to your own self-hosted `docker compose` instance or a community Movet Cloud.
3. **Hybrid** — Instant local LAN control for Home Assistant + remote access at the same time.

> **Gate Safety Notice:** Movet wires strictly in parallel to the motor board's low-voltage **START / OPEN** and **PEDESTRIAN** command inputs and never bypasses photocells, safety edges, flashing beacons, or obstacle-detection torque limits. All safety functions remain 100% under the control of the certified gate controller. Disconnect mains power to the gate controller before wiring.

> **Disclaimer:** Movet is an independent open-hardware project and is not affiliated with, endorsed by, or manufactured by FAAC, Came, Nice, BFT, Hörmann, Somfy, or any other gate automation manufacturer. Brand names are used solely to indicate compatibility.

## Repository Layout

- [`hardware/`](hardware/) — Prototype BOM, isolated ESP32-C6 PCB v1 specifications (`46 × 30 mm`), schematic notes, JLCPCB BOM, and compact 3D-printable enclosure (`50 × 34 × 16 mm`).
- [`firmware/`](firmware/) — Modular C++17 firmware (`movet_gate` state machine with dual limit-switch position tracking, idempotent open/close, pedestrian pulse, travel timeout fault detection, cooldown, open-too-long alert, and native Unity unit tests).
- [`cloud/`](cloud/) — Lightweight, self-hostable open-source cloud server (Go 1.24) + embedded mobile-first gate PWA + `docker-compose.yml`.
- [`ha-integration/`](ha-integration/) — Local Home Assistant custom integration with mDNS auto-discovery (`cover` with `CoverDeviceClass.GATE`, `button` for pedestrian open, `binary_sensor` for fault and endstops).
- [`docs/`](docs/) — System architecture, real-world gate controller wiring guide (`WIRING_GUIDE.md`), and EU CE / RED EN 18031-1 / CRA / machinery safety checklist (`COMPLIANCE.md`).

## Quickstart

### 1. Run the Open-Source Cloud locally
```bash
cd cloud
MOVET_ALLOW_INSECURE_DEV=true go run ./cmd/movet-cloud
# Open http://localhost:8080
```
Or with Docker:
```bash
cd cloud
docker compose up -d
```

### 2. Run Firmware Unit Tests (no hardware required)
```bash
cd firmware
pio test -e native
```

### 3. Wire a Gate Controller Prototype
See [`hardware/PROTOTYPE_BOM.md`](hardware/PROTOTYPE_BOM.md) and [`docs/WIRING_GUIDE.md`](docs/WIRING_GUIDE.md).

## License

- Software (`firmware/`, `cloud/`, `ha-integration/`): **Apache-2.0**
- Hardware (`hardware/`): **CERN-OHL-S v2** (Strongly Reciprocal Open Hardware License)
