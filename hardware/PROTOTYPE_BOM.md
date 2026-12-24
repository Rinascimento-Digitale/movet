# Movet v1 — Prototype Bill of Materials (BOM)

Hand-solderable breadboard / perfboard prototype for testing Movet on an automatic gate or garage door controller before ordering the assembled SMT PCB.

## Core Components (Target Prototype Cost: ~16–20 EUR)

| Qty | Component | Purpose | Typical Cost (EUR) |
|---:|---|---|---:|
| 1 | ESP32-C6-DevKitC-1 (or ESP32-C6-MINI-1 breakout) | Wi-Fi 6 MCU (BLE disabled in firmware via `btStop()`) | 6.00 |
| 1 | MB6S (Bridge rectifier, 600V / 0.5A) + TPS560430 buck module | 12–24V AC/DC gate accessory rail power input -> 3.3V | 2.20 |
| 2 | TLP241A (PhotoMOS NO SSR, 40V / 2A) | Silent, polarity-independent `OPEN_FULL` and `OPEN_PED` dry contacts | 2.40 |
| 2 | LTV-814S / LTV-814 (AC/DC bi-directional optocoupler) | Galvanically isolated `LIMIT_CLOSED` and `LIMIT_OPEN` reed/limit inputs | 0.80 |
| 1 | SMBJ30CA (Bi-directional TVS diode, 30V) | Surge protection on 12–24V AC/DC accessory power input | 0.25 |
| 1 | 6-pin removable screw terminal (KF2EDG-3.5mm) | Solderless wiring for accessory power + `OPEN_FULL` + `OPEN_PED` | 0.65 |
| 1 | 4-pin screw terminal (3.5mm) | Wiring for `LIMIT_CLOSED` and `LIMIT_OPEN` magnetic reed sensors | 0.45 |
| 2 | Waterproof magnetic reed switches (NO/NC, IP67) | Real gate endstop sensing (closed and fully open positions) | 3.50 |
| 2 | 330 Ohm 1/4W + 2 x 2.2 kOhm 1/2W resistors | PhotoMOS LED drive and optocoupler input current limiting | 0.20 |
| 1 | 3D-printed enclosure (`enclosure/movet_proto_case.stl`) | Compact `50 × 34 × 16 mm` case (fits inside IP55 gate control box) | 0.90 |

## Optional Bench Test Rig

- 24V AC bell/gate transformer (or 12–24V DC bench supply) connected to `VIN_1 / VIN_2`.
- Two toggle switches simulating `LIMIT_CLOSED` and `LIMIT_OPEN` reed sensors.
- Two LEDs + 1 kOhm resistors across `OPEN_FULL` and `OPEN_PED` to verify pulse clamping and cooldown behavior.
