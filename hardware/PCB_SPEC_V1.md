# Movet v1 — Universal Isolated Gate & Garage PCB Specification

## Design Goals

1. **Compact PCB (`46.0 × 30.0 mm`)** designed to fit cleanly inside the existing IP55/IP65 weatherproof enclosure of FAAC, Came, Nice, BFT, Hörmann, or Somfy control boards.
2. **Direct 12–24V AC/DC Gate Accessory Power + USB-C 5V Fallback**:
   - `MB6S` full-wave bridge rectifier + `SMBJ30CA` bi-directional TVS + `500 mA` PPTC polyfuse + `TPS560430YFDBVR` synchronous buck regulator (`4.5–36V` input -> `3.3V` / `600 mA`) accepts 12V AC, 24V AC, 12V DC, or 24V DC directly from the gate board's accessory rail without caring about polarity.
   - USB-C 5V port (with `CC1/CC2` 5.1 kOhm pulldowns and `SS34` OR-ing diode) provides bench flashing and optional standalone 5V powering.
3. **Complete Galvanic Isolation (> 2.5 kVrms)** on all control outputs and endstop inputs:
   - `OPEN_FULL` (`FULL_A / FULL_B`) and `OPEN_PED` (`PED_A / PED_B`): Two Normally-Open PhotoMOS solid-state relays (`TLP241A`, 40V / 2A continuous, < 0.1 Ohm Ron) — completely silent, non-polarized, zero contact bounce, and fail-safe OPEN on power loss or boot.
   - `LIMIT_CLOSED` and `LIMIT_OPEN`: Two bi-directional AC/DC optocouplers (`LTV-814S`) supporting either existing 12–24V AC/DC gate limit-switch signals or passive magnetic reed switches excited via the gate board's accessory rail.
4. **Wi-Fi Only (No BLE)**: Uses `ESP32-C6-MINI-1-N4` with Bluetooth radio permanently disabled in firmware (`btStop()`) to eliminate Bluetooth SIG qualification overhead.
5. **EU RED / CRA Ready**: Hardware supports Secure Boot v2 + Flash Encryption with user-programmable `KEY1` BYOK slot.

## GPIO Allocation (`ESP32-C6-MINI-1-N4`)

| GPIO | Signal | Direction | Description |
|---|---|---|---|
| GPIO2 | `LIMIT_CLOSED_N` | Input (pull-up) | Active-low output from `LTV-814S` (U5) — gate closed endstop |
| GPIO3 | `LIMIT_OPEN_N` | Input (pull-up) | Active-low output from `LTV-814S` (U6) — gate fully open endstop |
| GPIO4 | `OPEN_FULL_DRV` | Output (active-high) | Drives `TLP241A` (U3) NO PhotoMOS for full open/close pulse |
| GPIO5 | `OPEN_PED_DRV` | Output (active-high) | Drives `TLP241A` (U4) NO PhotoMOS for pedestrian partial-open pulse |
| GPIO7 | `STATUS_LED` | Output | Status / fault indicator LED (active-high) |
| GPIO9 | `BOOT_BTN` | Input | Factory reset / SoftAP onboarding trigger (hold 5 s) |
| GPIO12 / GPIO13 | `USB_D- / USB_D+` | I/O | Native USB-Serial/JTAG flashing & console |

## Mechanical & Clearance Rules

- **Board size**: `46.0 × 30.0 mm`, 2-layer FR-4, 1.6 mm thickness, 1 oz copper.
- **Isolation moat**: Minimum `2.5 mm` creepage/clearance slot separating the ESP32-C6 digital ground from the isolated PhotoMOS outputs and optocoupler inputs.
- **Antenna keep-out**: `ESP32-C6-MINI-1` PCB antenna placed on the `-X` edge opposite the terminal block with full copper keep-out on both layers.
- **Connectors**:
  - `-X` edge: USB-C receptacle (centered) for 5V fallback and flashing.
  - `+X` edge: 6-pin 3.5 mm removable screw terminal (`VIN_1`, `VIN_2`, `FULL_A`, `FULL_B`, `PED_A`, `PED_B`).
  - `+Y` edge: 4-pin 2.54 mm / 3.5 mm header (`LIM_CL+`, `LIM_CL-`, `LIM_OP+`, `LIM_OP-`) for magnetic reed / endstop switches.
