# Movet — EU Compliance & Gate Safety Checklist

## 1. Machinery & Gate Automation Safety (EN 12453 / EN 13241)

- **Zero Safety Bypass**: Movet connects strictly in parallel to the gate controller's user-facing low-voltage dry-contact command inputs (`START` / `OPEN` / `PED`). It **never** bridges, interrupts, or overrides:
  - Infrared safety photocells (`PHOTO` / `CX` / `CY`)
  - Resistive or pneumatic safety edges (`STOP` / `8k2`)
  - Motor obstacle-detection torque / encoder crush protection
  - Flashing warning beacons or emergency stop buttons
- **Fail-Safe Command Outputs**: Both `TLP241A` PhotoMOS outputs are Normally-Open (Form A) with hardware `100 kOhm` pulldowns on `GPIO4`/`GPIO5`. On power loss, brownout, crash, or OTA reboot, both outputs stay **OPEN** — the gate can never be triggered unexpectedly.
- **No Blind Auto-Close**: Movet intentionally exposes `auto_close_s` as an **open-too-long warning flag** (`open_too_long`) rather than automatically closing an unattended gate without line-of-sight verification. Automatic timed closing, if desired, must remain configured on the certified gate controller where photocells and safety edges are enforced.
- **Fault Detection**: If a commanded movement fails to reach its endstop within `max_travel_s` (default `35 s`), or if both endstops trigger simultaneously, Movet transitions to `fault` and flags the anomaly in Home Assistant and the PWA.

## 2. Radio & EMC (RED 2014/53/EU + EN 18031-1)

- **Pre-certified Radio Module**: `ESP32-C6-MINI-1-N4` (CE RED certified for 2.4 GHz Wi-Fi).
- **Wi-Fi Only**: Bluetooth/BLE is permanently disabled in firmware (`btStop()`), eliminating Bluetooth SIG listing requirements.
- **RED EN 18031-1 (Cybersecurity)**:
  - Mandatory per-device Bearer token authentication on `/api/v1/command` (`Authorization: Bearer <token>`).
  - No default shared passwords in production: SoftAP onboarding uses a per-device random WPA2 passphrase printed on the device QR label.
  - Remote cloud uplink enforces TLS 1.2+ (`wss://` on port 443) with per-device token authentication.
  - Signed OTA updates with rollback protection.

## 3. Cyber Resilience Act (CRA) & User Ownership

- **Secure Boot v2 + Flash Encryption** supported with an open **`KEY1` BYOK** slot so owners can flash ESPHome or custom firmware without vendor lock-in.
- **Zero forced cloud**: 100% of core features (position tracking, smart open/close, pedestrian open, fault detection, Home Assistant integration) run locally on the LAN.

## 4. Electrical Safety (LVD / SELV)

- **Extra-Low Voltage (SELV)**: All terminals operate strictly at <= 24V AC / 30V DC. Movet never connects to 230V AC mains.
- **Galvanic Isolation**: > 2.5 kVrms isolation across `TLP241A` PhotoMOS outputs and `LTV-814S` optocoupler inputs, plus `SMBJ30CA` surge suppression and `500 mA` PPTC protection on the accessory power input.
