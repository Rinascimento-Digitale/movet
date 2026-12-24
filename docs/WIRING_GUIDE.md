# Movet Wiring Guide — Automatic Gate & Garage Controllers

> **Safety First:** Disconnect 230V AC mains power at the circuit breaker before opening the gate control box. Verify with a multimeter that accessory terminals are extra-low voltage (`12–24V AC/DC`). Movet wires **strictly in parallel** to existing dry-contact pushbuttons and never modifies photocells, safety edges, or motor power wiring.

## Common Gate & Garage Control Boards

Because Movet's `VIN_1 / VIN_2` input has an internal full-wave bridge rectifier (`MB6S`) and `OPEN_FULL` / `OPEN_PED` are floating, non-polarized PhotoMOS contacts (`TLP241A`), polarity does not matter on any terminal pair.

| Brand / Board Family | 12–24V Accessory Power (`VIN_1 / VIN_2`) | Full Open/Close (`FULL_A / FULL_B`) | Pedestrian (`PED_A / PED_B`) | Notes |
|---|---|---|---|---|
| **FAAC 455D / E045 / 740 / 741** | `+24V` and `-` (or `7–8` / `9–11`) | `OPEN A` (`1`) and `MINUS` (`7`/`-`) | `OPEN B` (`2`) and `MINUS` (`7`/`-`) | Verify `Logic` mode (EP / A / S) for step-by-step |
| **Came ZA3 / ZF1N / ZBX7N / ZN7** | `10` and `11` (24V AC) | `2` and `7` (or `2–3P` for open) | `2` and `3P` (partial open) | `2` is common; `10–11` provides 24V AC |
| **Nice Robus / Run / MC800 / MC824H** | `24V` Acc / `SCA` or `BLUEBUS` aux 24V | `SBS` (Step-by-Step) pair | `OPEN` / `AUX IN` (configured as PED) | Check board manual for 24V accessory output rating |
| **BFT Deimos / Phobos / Thalia / Hamal** | `50` and `51` (24V AC/DC aux) | `60` (`COM`) and `61` (`START`) | `60` (`COM`) and `62` (`PED`) | `60` is common for both `START` and `PED` |
| **Hörmann SupraMatic / ProMatic (3/4)** | `24V DC` (`+` / `-`) or UAP1 rail | `20` and `21` (impulse input) | `20` and `23` (partial / ventilation) | Some Series 4 models require HCP-bus adapter or dry-contact option |
| **Somfy Elixo / Ixengo / Dexxo** | `24V` Aux (`+` / `-`) | `START` / `Key` dry-contact pair | `PED` dry-contact pair | Check DIP switch for pedestrian leaf width |

*Note: Always confirm terminal numbering against the exact silk-screen and revision manual of your control board, as manufacturers occasionally change terminal indices across firmware/hardware revisions.*

## Wiring Magnetic Reed Limit Switches (`LIMIT_CLOSED` & `LIMIT_OPEN`)

Real position feedback is what turns a blind "toggle button" into a reliable smart gate cover in Home Assistant.

### Option A: Dedicated Waterproof Magnetic Reed Switches (Recommended)
1. Mount an IP67 magnetic reed switch at the **closed** endstop and a second one at the **fully open** endstop (with the magnet on the moving gate leaf or garage rail trolley).
2. Wire each reed switch in series with the gate board's 12–24V AC/DC accessory rail and Movet's optoisolated input:
   - `Accessory +/AC1` → Reed Switch (Closed) → `LIM_CL+`; `LIM_CL-` → `Accessory -/AC2`
   - `Accessory +/AC1` → Reed Switch (Open) → `LIM_OP+`; `LIM_OP-` → `Accessory -/AC2`
3. When the gate reaches the magnet, the reed closes, energizing the `LTV-814S` optocoupler LED (~5–10 mA) and pulling `GPIO2` (`LIMIT_CLOSED_N`) or `GPIO3` (`LIMIT_OPEN_N`) low.

### Option B: Tapping Existing Board Limit Switches
If your sliding gate motor already has 12–24V limit-switch indicators (`FCA` / `FCC`), verify whether they are normally-open or normally-closed and connect across `LIM_CL+ / LIM_CL-` and `LIM_OP+ / LIM_OP-`. Because `LTV-814S` provides > 2.5 kVrms isolation and draws < 10 mA, it does not load or interfere with the motor controller logic.
