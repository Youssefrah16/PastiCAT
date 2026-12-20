# PastiCAT — Automated Medication Dispenser

**English** · [Español](README.es.md) · [Català](README.ca.md)

**PastiCAT** is a functional IoT medication dispenser built by a 3-student team as our **CFGM SMX Final Project** (*Institut Pla de l'Estany*, Banyoles, Girona — 2025/2026).

It combines real-time hardware control (**Arduino UNO — C++**), a local edge server (**Raspberry Pi 3B + Python 3 + SQLite + Flask**), a bidirectional **Telegram Bot**, and a **3D-printed 21-slot carousel** validated with nursing care (*CAI*) faculty.

<p align="center">
  <img src="./media/01_final_prototype.jpg" alt="PastiCAT final assembled prototype showing LCD TOCA PASTILLA!" width="420" />
</p>

> **CAD & demo notes:**
> - Original Fusion 360 (`.f3d`) and `.stl` files were lost after a summer PC reset; technical blueprints and the assembly render are preserved in [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md).
> - **Demo video (silent, 15.7 s):** [Watch `media/demo/pasticat_demo.mp4`](./media/demo/pasticat_demo.mp4) — real prototype dispensing, Telegram alert, and live Flask history log.

---

## Problem & Clinical Validation

Older adults taking multiple daily medications face three concrete issues: forgotten doses, accidental double-dosing, and lack of visibility for caregivers.

Before modeling in Fusion 360, we built a **cardboard proof of concept** and ran a structured validation interview with a **CAI (Auxiliary Nursing Care) instructor** at our school. Four direct design decisions came from that session:
- **Loud, insistent buzzer — capped at 10 minutes:** unmistakable for users with hearing loss or a loud TV, without disturbing neighbors if nobody is home. After 10 min, it silences itself and escalates to Telegram.
- **Zero menus for the patient:** only status LEDs, sound, and one confirmation button.
- **Remote dose skip (`'S'`):** caregivers can silence the alarm and advance the carousel remotely via Telegram if the patient is away.
- **Paper label template instead of 3D-embossed days:** easier to reload without mixing slots and adaptable to any schedule at zero cost.

---

## System Architecture

```mermaid
flowchart LR
    MCU["Arduino UNO (C++)<br/>28BYJ-48 + LCD I2C + LEDs + Buzzer + 3 Buttons"]
    RPI["Raspberry Pi 3B (Python 3)<br/>escolta_arduino.py (Serial + Telegram)"]
    DB[("SQLite<br/>PASTICAT_DB_PATH")]
    WEB["Flask Dashboard<br/>servidor_web.py (:5000)"]
    TG["Telegram Bot<br/>Alerts + 'Ignore dose' button"]

    MCU <-->|"USB Serial 9600 baud (USB-B <-> USB-A)<br/>DOSI_OK / ALERTA_OBLIT / DOSI_RECUPERADA / 'S'"| RPI
    RPI --> DB
    WEB --> DB
    RPI <-->|"HTTPS Bot API"| TG
```

- **Detailed architecture, state machine, serial protocol & known bugs:** [`docs/architecture.md`](./docs/architecture.md)
- **Pinout, logical wiring diagram, CAD blueprints & real budget:** [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md)

### Key Technical Decisions
- **Dual-board separation:** Arduino handles deterministic hardware control in C++; Raspberry Pi handles Linux, SQLite, networking, and Telegram.
- **Motor coil thermal protection:** `apagarMotor()` sets `D10`–`D13` `LOW` after every move so the `28BYJ-48` does not overheat during the 8-hour idle cycle.
- **Anti-jam mechanical ramp:** trapezoidal chute (`50 mm` top -> `60 mm` bottom, `R32` bends) prevents pills from wedging sideways.
- **Budget discipline:** initial estimate was **€63.98**; after cutting the 7" DSI screen, powerbank, 4×4 keypad, and unreliable IR sensor — and reusing lab hardware plus scrap wood — actual out-of-pocket spend dropped **under €20**.

---

## Visual Walkthrough

| Early Notebook Sketch | Cardboard Validation Prototype |
|---|---|
| ![Initial sketch](./media/02_initial_sketch.jpg) | ![Cardboard prototype open](./media/03_cardboard_prototype_open.jpg) |

| Fusion 360 Assembly (early layout) | Logical Wiring Diagram |
|---|---|
| ![CAD assembly](./media/04_cad_assembly.png) | ![Wiring diagram](./media/wiring_schematic.svg) |

| Carousel Blueprint (`Ø185`, `21 × 17.14°`) | Anti-Jam Ramp Blueprint (`50 → 60 mm`) |
|---|---|
| ![Carousel blueprint](./media/06_blueprint_carousel.png) | ![Ramp blueprint](./media/09_blueprint_ramp.png) |

*Note: In the final wooden enclosure (`01_final_prototype.jpg`), the 3 status LEDs sit on the left side and a compact yellow pushbutton was used instead of the planned 60 mm arcade button.*

---

## Repository Structure

```text
PastiCAT/
├── firmware/
│   ├── pasticat_normal/pasticat_normal.ino   # Original SMX C++ firmware (8h · 10 min alarm)
│   ├── pasticat_demo/pasticat_demo.ino       # Demo C++ firmware (15s · 30s alarm)
│   └── prototypes/                           # Historical evolution (v1 motor test, v3 LCD/LEDs)
├── raspberry/
│   ├── escolta_arduino.py                    # USB serial listener + Telegram bot + SQLite writer
│   ├── servidor_web.py                       # Flask dashboard server (port 5000)
│   └── templates/index.html                  # Responsive web dashboard
├── docs/
│   ├── architecture.md                       # Architecture, FSM, protocol & honest bug list
│   └── hardware_and_3d.md                    # Pinout, CAD blueprint dimensions & budget
├── media/                                    # 8 curated images/blueprints + wiring SVG + silent demo MP4
├── .env.example                              # Telegram token / chat ID / DB path template
├── requirements.txt
└── LICENSE                                   # MIT
```

---

## Quick Start

### 1. Arduino UNO (C++)
1. Open [`firmware/pasticat_normal/pasticat_normal.ino`](./firmware/pasticat_normal/pasticat_normal.ino) (or `pasticat_demo.ino` for quick testing) in **Arduino IDE**.
2. Install `LiquidCrystal_I2C` (address `0x27`, 16×2); `Wire` and `Stepper` are built-in.
3. Wire according to [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md) and upload.

### 2. Raspberry Pi (Python 3 + SQLite + Flask)
```bash
git clone https://github.com/Youssefrah16/PastiCAT.git
cd PastiCAT

python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt

cp .env.example .env
# Set TELEGRAM_BOT_TOKEN, TELEGRAM_CHAT_ID, optional PASTICAT_DB_PATH & STARTUP_DELAY_SEC

python3 raspberry/escolta_arduino.py   # Serial + Telegram daemon
python3 raspberry/servidor_web.py      # Web dashboard at http://<PI_IP>:5000
```

---

## Post-SMX Code Review & Fixes

Original Arduino C++ firmware is kept **verbatim** as delivered in May 2026 (known issues are transparently listed in [`docs/architecture.md`](./docs/architecture.md#5-known-limitations-honest-audit)). On the Raspberry Pi side, I applied a focused hardening pass:

- **Fixed badge case-sensitivity & mobile date (`index.html`):** template checked capitalized strings (`'Correcta'`, `'Oblit'`, `'Recuperada'`, `'Ignorat'`) while Python inserts lowercase strings; fixed with `|lower`, safe timestamp split, visible date on mobile, and honest `"Auto-refresh 5s"` status pill.
- **Added thread synchronization & reconnect fix (`escolta_arduino.py`):** added `db_lock`/`serial_lock` (`threading.Lock`), fixed closed-port reconnect bug (`arduino is not None and arduino.is_open`), validated `chat.id` on Telegram callbacks, only logs `"ignorat manualment"` when `'S'` is actually sent over serial, added HTTP timeouts, `time.sleep(0.1)` idle sleep, and `errors='ignore'` decoding.
- **Wired `.env` loading in both Python scripts:** added `load_dotenv()` and `PASTICAT_DB_PATH` in **both** `escolta_arduino.py` and `servidor_web.py` (plus optional `STARTUP_DELAY_SEC` and missing-DB handling).

---

## What I Would Improve Today (1st-Year DAM Perspective)

1. **Deduplicate firmware & fix LCD/timing bugs:** merge `pasticat_normal.ino` and `pasticat_demo.ino` with `#ifdef DEMO_MODE`, shorten strings to fit 16 columns (and format `HH:MM:SS`), guard `'S'` to alarm/missed states only, add `tempsRef = millis();` after dispensing, and add a **DS3231 RTC** so schedules survive power loss or serial DTR resets.
2. **Fix stepper cumulative drift:** `2048 / 21 = 97.52` steps loses ~11 steps (~1.9°) per week — use a **fractional accumulator** (`97`/`98` alternating) plus a **Hall-effect homing sensor** on slot 0.
3. **Structured API & security:** add `GET /api/events` + `fetch()` instead of `location.reload()`, add basic auth, separate `doses`/`schedules` tables, and power the stepper from a dedicated 5V rail.
4. **Ops & testing:** replace `crontab` with `systemd` services + structured `logging`, and add `pytest` unit tests mocking serial and Telegram.

---

## Team Role & License

Built in a 3-student team at *Institut Pla de l'Estany* (CFGM SMX, 2025/2026):
- **Youssef Rahmouni** — Product Owner / Coordinator: system architecture, electronics & wiring, Arduino C++ firmware, Raspberry Pi Linux setup, Python/SQLite/Telegram daemon, and Flask dashboard.
- **2 Teammates** — Scrum/Kanban coordination, Fusion 360 3D modeling, documentation, prototyping, and physical assembly. *(During final crunch weeks, everyone helped across hardware, woodwork, and integration. Teammates' personal names are omitted for privacy.)*

Licensed under **MIT** — see [`LICENSE`](./LICENSE).
