# Hardware, Pinout, 3D Blueprints & Budget — PastiCAT

> **Note on CAD source files:** Original Autodesk Fusion 360 (`.f3d`) and `.stl` files were lost after a summer PC reset (stored on a USB drive from the previous school). Technical drawings and the full CAD assembly render below are preserved from the project documentation.

---

## 1. Arduino UNO Pinout & Logical Schematic

Matches `firmware/pasticat_normal/pasticat_normal.ino`:

| Arduino UNO Pin | Component | Mode / Bus | Purpose |
|---|---|---|---|
| `D3` | Active buzzer (5V) | `OUTPUT` (`tone`) | 1000 Hz alarm toggled every 500 ms |
| `D4` | Red LED (+ 220 Ω resistor) | `OUTPUT` | State 3 — Missed dose alert |
| `D5` | Yellow LED (+ 220 Ω resistor) | `OUTPUT` | State 0 — Waiting / dose skipped |
| `D6` | Green LED (+ 220 Ω resistor) | `OUTPUT` | State 1/2 — Alarm active & dose dispensed |
| `D7` | Main pushbutton (yellow tactile) | `INPUT_PULLUP` | Pressed = `LOW`. Confirms/dispenses or recovers missed dose |
| `D8` | Calibration button (+) | `INPUT_PULLUP` | Advances carousel `+97` steps manually |
| `D9` | Calibration button (−) | `INPUT_PULLUP` | Rewinds carousel `−97` steps manually |
| `D10, D11, D12, D13` | ULN2003 driver -> `28BYJ-48` | `Stepper(2048, 13, 11, 12, 10)` | Drives 21-slot carousel; coils turned `LOW` in idle |
| `A4 (SDA)` / `A5 (SCL)` | LCD 16×2 I2C | I2C (`0x27`) | Countdown timer and status prompts |
| `5V` / `GND` | Breadboard power rails | 5V DC | Supplies LCD, ULN2003, buttons, and LED cathodes |
| `USB Type-B` | **Raspberry Pi 3B USB-A** | Serial 9600 baud | Bidirectional telemetry & Arduino power |

<p align="center">
  <img src="../media/wiring_schematic.svg" alt="PastiCAT accurate logical wiring diagram" width="100%" />
</p>

> **Empirical prototype notes:**
> - Decoupling capacitors were added directly on the breadboard during assembly to reduce motor noise/button bounce; they are noted here for transparency rather than drawn as an exact PCB schematic.
> - Powering the `28BYJ-48` directly from the Arduino `5V` rail works for short demos, though a dedicated external `5V` supply is recommended for continuous operation.

---

## 2. Mechanical Design (Fusion 360 Blueprints)

Precision mechanical parts were modeled parametrically in Autodesk Fusion 360 and printed in **PLA** on a **Bambu Lab** 3D printer at the institute. Because printing a full enclosure would have blocked shared school printers, the **outer box was built from scrap workshop wood** painted matte black (note: in the final wooden build, the 3 status LEDs were mounted on the **left** side of the front panel rather than the right side shown in the earlier CAD assembly).

### Verified Dimensions (from technical drawings)

| Part | Blueprint | Key Dimensions |
|---|---|---|
| **Rotating Carousel** (`ruleta giratoria`) | [06_blueprint_carousel.png](../media/06_blueprint_carousel.png) | Outer `Ø185 mm`, inner wall `Ø180 mm`, height `15 mm`, divider/wall `3 mm`, label ring `Ø95 mm`, central hollow `Ø55 mm`, shaft bore `Ø5.2 mm` with `3.15 mm` flat, **21 slots × `17.14°`** |
| **Circular Base** (`base`) | [07_blueprint_base.png](../media/07_blueprint_base.png) | Outer `Ø195 mm`, inner `Ø190 mm` (`2.5 mm` radial clearance around carousel), height `20 mm`, floor `5 mm`, drop cutout length `45 mm` |
| **Motor Support** (`Suport base`) | [08_blueprint_support.png](../media/08_blueprint_support.png) | Total span `230 mm`, thickness `5 mm`, semicircular motor cradle `R40` (`R47.5` outer), 3 T-arms `20 mm` wide with `Ø5 mm` mounting holes |
| **Anti-Jam Ramp** (`rampa`) | [09_blueprint_ramp.png](../media/09_blueprint_ramp.png) | Upper width `50 mm`, lower width `60 mm` (trapezoidal flare), curved elbows `R32`, output lip `15 mm` high |

> **Clinical design detail:** The CAD carousel initially had embossed Catalan day labels (`Dilluns`–`Diumenge` + `1, 2, 3`). After validation with a nursing care (CAI) instructor, the final build used a **printed paper template under the lid** so caregivers can change schedules at zero cost.

### Blueprint & CAD Gallery

| Carousel (`ruleta giratoria`) | Circular Base (`base`) |
|---|---|
| ![Carousel blueprint](../media/06_blueprint_carousel.png) | ![Base blueprint](../media/07_blueprint_base.png) |

| Motor Support (`Suport base`) | Anti-Jam Ramp (`rampa`) |
|---|---|
| ![Support blueprint](../media/08_blueprint_support.png) | ![Ramp blueprint](../media/09_blueprint_ramp.png) |

| Full CAD Assembly (early layout) |
|---|
| ![CAD assembly](../media/04_cad_assembly.png) |

---

## 3. Budget Summary (Initial Plan vs. Final Prototype)

The initial spreadsheet estimated **€63.98** assuming external purchases and extra features. Due to budget and procurement constraints, we simplified the build to **under €20 out of pocket**:

| Item | Initial Plan | Final Prototype | Why Changed |
|---|---:|---|---|
| Raspberry Pi 3B + Arduino UNO | €0.00 | **Kept** (€0.00) | Reused from institute lab |
| PLA filament + wood + matte black paint | €16.06 (est.) | **Reused** (€0.00) | School printer & scrap workshop wood |
| 7" DSI Touchscreen | €16.89 | **Cut -> LCD 16×2 I2C** | Lower cost; nursing instructor advised zero menus for elderly users |
| 10,000 mAh Pass-Through Powerbank (UPS) | €15.00 | **Cut -> Wall power** | Reduced wiring complexity & avoided restricted online purchase |
| 4×4 Matrix Keypad | €0.87 | **Cut -> Physical cam lock** | Simpler and more intuitive for caregivers |
| TCRT5000 IR Drop Sensor | €0.99 | **Cut** | Unreliable readings during testing |
| `60 mm` Arcade Button (planned) | €0.99 | **Compact yellow pushbutton** | Used available tactile switch in final box |
| Stepper `28BYJ-48` + `ULN2003`, cam lock, breadboard, LEDs, buzzer, Dupont wires, capacitors | ~€10–15 | **Kept** (<€20 total) | Capacitors added empirically to stabilize motor power and switch bounce |
