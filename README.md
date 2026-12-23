# 220V AC to 3.3V–12V Adjustable Buck Converter

Closed-loop digital buck converter converting 220 Vrms AC mains to an adjustable 3.30 V–12.00 V DC output with live setpoint and output voltage display on a 16×2 character LCD. Includes the Proteus 8 schematic, fully routed 2-layer PCB layout, board outline DXF, ATmega328P firmware source, and compiled `.hex` image.

> **High-Voltage Safety Warning:** The primary side of this design connects directly to 220 V AC mains, which is lethal. Isolate the mains input during testing, verify transformer insulation and enclosure protection before powering live hardware, and use a current-limited isolation transformer during bench bring-up.

## Key Specifications

| Parameter | Value |
| --- | --- |
| AC Input | 220 Vrms, 50 Hz (isolated via step-down transformer `TR1`) |
| Rectified DC Bus (`VBUS`) | ~21 V DC (filtered with `470 uF` + `100 nF`) |
| Adjustable Output (`VOUT`) | 3.30 V – 12.00 V DC (set via `RV1` 10 kΩ potentiometer) |
| Controller | ATmega328P @ 8 MHz internal clock (`CLKDIV8=1`) |
| Switching Frequency | 8.0 kHz Fast PWM (`Timer1` Mode 14, `ICR1 = 999` on `PB1/OC1A`) |
| Control Loop | Fixed-point PI feedback controller reading `ADC0` (`20k / 10k` divider) and `ADC1` (`RV1`) |
| Display | LM016L 16×2 LCD (4-bit mode) showing `SET` and `OUT` voltages |
| Logic Rail (`V5`) | +5 V via `7805` linear regulator (`U3`) |
| PCB Dimensions | 140 mm × 90 mm, 2-layer through-hole layout |
| Routing & Clearance | 100% routed (64 traces, 4 vias, 0 DRC errors, 0 unroutes, 0 shorts) |
| HV Isolation | 12.85 mm minimum body clearance between `TR1` and secondary circuitry |

## Schematic & PCB Previews

### Schematic (Proteus 8 ISIS)
![Schematic](docs/images/schematic.png)

### 2D PCB Layout (Proteus 8 ARES)
![2D PCB Layout](docs/images/pcb_2d.png)

### 3D PCB View
![3D PCB View](docs/images/pcb_3d.png)

## Circuit Overview

The schematic is organized left-to-right into five functional sections:

1. **AC Mains & Isolation (`V1`, `TR1`, `R1`):** 220 Vrms input feeds the step-down isolation transformer `TR1`. `R1` (10 MΩ) is simulation-only (`PACKAGE=NULL`) for SPICE convergence across the floating primary and is excluded from the physical PCB.
2. **Rectification & 5 V Logic Supply (`BR1`, `C1`, `C2`, `U3`, `C4`):** Full-wave bridge rectifier `2W04G` and bulk/decoupling capacitors produce the `VBUS` rail. `U3` (`7805`) and `C4` regulate the +5 V rail for the microcontroller, LCD, and reference potentiometer.
3. **Buck Power Stage & High-Side Gate Driver (`R10`, `Q1`, `R9`, `R8`, `Q2`, `D1`, `L1`, `C3`, `R2`, `VM1`):** `PB1` PWM drives NPN level shifter `Q1` (`2N2222`), switching the high-side P-channel MOSFET `Q2` (`IRF6215`). `D1` (`6TQ045` Schottky diode), `L1` (1 mH inductor), and `C3` (100 µF) form the buck filter, with `R2` (100 Ω) as the nominal load and `VM1` as a simulation-only DC voltmeter (`PACKAGE=NULL`).
4. **Setpoint & Feedback (`RV1`, `R5`, `R6`, `C5`):** `RV1` (10 kΩ) generates the 0–5 V target voltage (`VSET` → `ADC1`), linearly mapped to 3.30–12.00 V. Output voltage is scaled by the `R5` (20 kΩ) / `R6` (10 kΩ) divider (0–15.00 V → 0–5.00 V) and filtered by `C5` (100 nF) into `ADC0` (`VSENSE`).
5. **Controller, Display & Test Header (`U2`, `R7`, `LCD1`, `J1`):** `U2` (`ATMEGA328P`) runs the PI regulation loop and updates `LCD1` (`LM016L`) over `PD2..PD7`. `R7` (10 kΩ) pulls `RESET` high. `J1` (`CONN-SIL4`) exposes `VBUS`, `VOUT`, `VSET`, and `V5` for probing.

## Bill of Materials (Physical PCB)

Simulation-only parts (`V1`, `VM1`, `R1`) have `PACKAGE=NULL` and are omitted from the PCB.

| Ref | Value / Part | Package | Notes |
| --- | --- | --- | --- |
| `TR1` | `TRAN-2P2S` | `TBLOCK-I4` | Step-down transformer header |
| `BR1` | `2W04G` | `BRIDGE2` | Full-wave bridge rectifier |
| `C1` | `470u` | `CAP30` | Input bulk filter capacitor |
| `C2` | `100n` | `CAP20` | Input decoupling capacitor |
| `C3` | `100u` | `CAP30` | Output filter capacitor |
| `C4` | `100n` | `CAP20` | 7805 output decoupling capacitor |
| `C5` | `100n` | `CAP20` | Feedback ADC filter capacitor |
| `D1` | `6TQ045` | `DO220` | Freewheel Schottky diode |
| `L1` | `1mH` | `RES50` | Buck power inductor |
| `Q1` | `2N2222` | `TO18` | Gate-driver NPN transistor |
| `Q2` | `IRF6215` | `TO220` | High-side P-channel MOSFET |
| `R2` | `100` | `RES60` | Load resistor |
| `R5` | `20k` | `RES40` | Feedback divider (upper) |
| `R6` | `10k` | `RES40` | Feedback divider (lower) |
| `R7` | `10k` | `RES40` | MCU reset pull-up |
| `R8` | `1k` | `RES40` | MOSFET gate pull-up |
| `R9` | `1k` | `RES40` | Gate drive collector resistor |
| `R10` | `10k` | `RES40` | Driver base resistor |
| `RV1` | `10k` | `PRE-VMIN` | Output voltage setpoint trimmer |
| `U2` | `ATMEGA328P` | `SPDIL28` | Microcontroller (8 MHz) |
| `U3` | `7805` | `P1` | +5 V linear regulator |
| `LCD1` | `LM016L` | `CONN-DIL14` | 16×2 LCD header |
| `J1` | `CONN-SIL4` | `CONN-SIL4` | Test header (`VBUS`, `VOUT`, `VSET`, `V5`) |

## Firmware

The controller firmware in [`firmware/buck_controller.c`](firmware/buck_controller.c) targets an `ATmega328P` running at `8 MHz` (`CLKDIV8=1`):

- **PWM:** Timer1 Fast PWM Mode 14 on `PB1/OC1A` (`ICR1 = 999`, 8.0 kHz, duty clamped between `5` and `880`).
- **ADC:** `ADC0` samples `VSENSE` (15.00 V full scale) and `ADC1` samples `VSET` (mapped to 3.30–12.00 V).
- **Control:** Fixed-point PI loop updating `OCR1A` with anti-windup clamping.
- **Display:** Drives `LM016L` in 4-bit mode (`PD2=RS`, `PD3=E`, `PD4..PD7=D4..D7`).

A prebuilt binary is included at [`firmware/build/buck_controller.hex`](firmware/build/buck_controller.hex). To rebuild with `avr-gcc`:

```bash
avr-gcc -mmcu=atmega328p -DF_CPU=8000000UL -Os -Wall -Wextra \
  firmware/buck_controller.c -o firmware/build/buck_controller.elf
avr-objcopy -O ihex -R .eeprom \
  firmware/build/buck_controller.elf firmware/build/buck_controller.hex
```

## Opening in Proteus 8

1. Clone or download this repository, preserving the folder layout.
2. Open `buck_220v_to_3v3_12v.pdsprj` in Proteus 8 Professional (8.13 or compatible).
3. `U2` points to the relative firmware path `firmware\build\buck_controller.hex`.
4. Switch between **Schematic Capture**, **PCB Layout**, and **3D Visualizer** tabs as needed.

## Repository Structure

```text
.
├── buck_220v_to_3v3_12v.pdsprj      # Proteus 8 schematic + routed 2-layer PCB
├── firmware/
│   ├── buck_controller.c            # ATmega328P PI controller + LCD firmware
│   └── build/
│       └── buck_controller.hex      # Compiled firmware image
├── hardware/
│   └── board_edge_140x90.dxf        # 140 x 90 mm PCB outline DXF
├── docs/
│   └── images/
│       ├── schematic.png
│       ├── pcb_2d.png
│       └── pcb_3d.png
├── LICENSE                          # MIT License
└── README.md
```

## License

Released under the [MIT License](LICENSE).
