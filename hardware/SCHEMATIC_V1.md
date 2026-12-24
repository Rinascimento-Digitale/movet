# Movet v1 — Schematic Architecture Notes

## 1. Universal 12–24V AC/DC + USB-C 5V Power Supply

```text
VIN_1 (12-24V AC/DC) ──[500mA PPTC]──┬──► [MB6S Bridge Rectifier] ──► [47uF 50V Bulk] ──[SS34]──┐
                                     │                                                           │
                                [SMBJ30CA]                                                       ├──► [TPS560430YFDBVR] ──► 3V3_DIG
                                     │                                                           │    (10uH, 22uF X5R)
VIN_2 (12-24V AC/DC) ────────────────┴──► [MB6S Bridge Rectifier] ──► GND_DIG                    │
                                                                                                 │
USB-C VBUS (5V) ───────────────────────────────────────────────────────[SS34]────────────────────┘
```

- `MB6S` full-wave bridge rectifies 12V AC or 24V AC (peak up to ~34V DC) and provides automatic polarity protection for 12–24V DC accessory outputs.
- `TPS560430YFDBVR` (rated up to 36V continuous input, 600 mA output) efficiently steps down to `3.3V` with minimal heat dissipation inside sealed outdoor gate control boxes.
- `CC1` and `CC2` on USB-C each have `5.1 kOhm` 1% pulldowns for reliable 5V bench powering.

## 2. Isolated Gate Command Outputs (`OPEN_FULL` & `OPEN_PED`)

```text
GPIO4 (OPEN_FULL_DRV) ──[330R]──► TLP241A (U3) LED Anode (Cathode -> GND_DIG)
  + [100k] pulldown on GPIO4 (guarantees OFF during MCU reset/boot)
FULL_A ──► U3 Pin 4 (40V / 2A PhotoMOS NO)
FULL_B ──► U3 Pin 6

GPIO5 (OPEN_PED_DRV)  ──[330R]──► TLP241A (U4) LED Anode (Cathode -> GND_DIG)
  + [100k] pulldown on GPIO5 (guarantees OFF during MCU reset/boot)
PED_A  ──► U4 Pin 4 (40V / 2A PhotoMOS NO)
PED_B  ──► U4 Pin 6
```

- Non-polarized floating PhotoMOS outputs connect directly in parallel to the gate board's `OPEN / START / SBS` and `PED / PARTIAL` dry-contact terminals regardless of whether the gate controller uses active-high, active-low, or AC logic.
- Hardware `100 kOhm` pulldowns guarantee the gate is never falsely triggered during power-on reset or OTA reboot.

## 3. Optoisolated Endstop Inputs (`LIMIT_CLOSED` & `LIMIT_OPEN`)

```text
LIM_CL+ ──[2.2k 0.5W]──► LTV-814S (U5) Anti-Parallel LEDs ──► LIM_CL-
3V3_DIG ──[10k]──┬──► GPIO2 (LIMIT_CLOSED_N)
                 ├──[100nF]── GND_DIG (RC noise filter)
                 └── Collector of U5 (Emitter -> GND_DIG)

LIM_OP+ ──[2.2k 0.5W]──► LTV-814S (U6) Anti-Parallel LEDs ──► LIM_OP-
3V3_DIG ──[10k]──┬──► GPIO3 (LIMIT_OPEN_N)
                 ├──[100nF]── GND_DIG (RC noise filter)
                 └── Collector of U6 (Emitter -> GND_DIG)
```

- Anti-parallel LEDs inside `LTV-814S` allow reading both **existing 12–24V AC/DC gate limit-switch signals** and **external magnetic reed switches** wired in series with the gate board's 12–24V accessory rail.
- Firmware debounces both endstop inputs (`50 ms` default) to reject vibration and relay noise.
