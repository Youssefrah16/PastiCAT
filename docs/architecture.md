# Technical Architecture — PastiCAT

This document describes the end-to-end architecture implemented in `firmware/` and `raspberry/`, including trade-offs, known bugs preserved in the original May 2026 firmware, and the post-project hardening pass applied to the Raspberry Pi scripts.

---

## 1. System Overview

The system splits responsibilities across two boards connected over **USB serial (`9600 baud`, Arduino USB-B → Raspberry Pi USB-A)**:

- **Arduino UNO (Real-time hardware layer — C++ `.ino`):** drives the stepper motor, LCD, LEDs, buzzer, and buttons without depending on Linux networking or OS scheduling.
- **Raspberry Pi 3B (Edge server & networking layer — Python 3):** runs a background daemon for USB serial + Telegram Bot API polling, persists events in local SQLite, and serves a lightweight Flask dashboard on the local network.

```mermaid
flowchart LR
    subgraph HW["Hardware Layer — Arduino UNO (C++)"]
        MCU["ATmega328P<br/>millis() loop + short delays"]
        STEP["28BYJ-48 + ULN2003<br/>97 steps (~17.14 deg)"]
        LCD["LCD 16x2 I2C (0x27)"]
        UI["3 LEDs + 5V Buzzer + 3 Buttons"]
        MCU --> STEP
        MCU --> LCD
        MCU <--> UI
    end

    subgraph RPI["Edge Server — Raspberry Pi 3B"]
        DAEMON["escolta_arduino.py<br/>Main thread: Serial 9600<br/>Daemon thread: Telegram polling"]
        DB[("SQLite<br/>PASTICAT_DB_PATH")]
        WEB["servidor_web.py<br/>Flask HTTP :5000"]
        DAEMON -->|db_lock| DB
        WEB -->|read-only| DB
    end

    subgraph EXT["Caregiver Interfaces"]
        TG["Telegram Bot API<br/>Alerts + inline 'Ignore dose'"]
        DASH["Web Dashboard (index.html)<br/>Auto-refresh 5s"]
    end

    MCU <-->|"USB Serial 9600 baud<br/>TX: DOSI_OK / ALERTA_OBLIT / DOSI_RECUPERADA<br/>RX: 'S' (skip dose)"| DAEMON
    DAEMON <-->|"HTTPS"| TG
    WEB -->|"HTTP LAN"| DASH
```

---

## 2. Arduino Firmware State Machine (`pasticat_normal.ino` / `pasticat_demo.ino`)

Both sketches are written in **C++ (Arduino framework)** and share the same 4-state logic. Only the startup banner and timers differ:

| Parameter | `pasticat_normal.ino` | `pasticat_demo.ino` |
|---|---|---|
| Dose interval (`segons`) | `28800` s (8 hours) | `15` s |
| Alarm timeout before missed alert | `600000` ms (10 minutes) | `30000` ms (30 seconds) |
| Startup LCD message | `SISTEMA LLEST!` | `MODE DEMO ACTIU!` |

```mermaid
stateDiagram-v2
    [*] --> WAIT: setup() complete

    WAIT: State 0 — Waiting (Yellow LED ON)<br/>Countdown via millis()<br/>D8/D9 manual calibration (+/-97 steps)
    ALARM: State 1 — Alarm Active<br/>Green LED + 1 kHz buzzer (500 ms toggle)<br/>LCD "TOCA PASTILLA!"
    DISPENSE: State 2 — Dispensing<br/>motor.step(97) + apagarMotor()<br/>TX DOSI_OK or DOSI_RECUPERADA
    MISSED: State 3 — Missed Dose<br/>Red LED ON · TX ALERTA_OBLIT<br/>LCD "PREM PER RECUPERAR"

    WAIT --> ALARM: segons <= 0
    ALARM --> DISPENSE: Main button D7 (estat_previ = 1)
    ALARM --> MISSED: Timeout (10 min / 30 s)
    MISSED --> DISPENSE: Main button D7 (estat_previ = 3)
    DISPENSE --> WAIT: Reset timer (after 3 s delay)
    WAIT --> WAIT: Serial RX 'S' (note: resets timer even while waiting)
    ALARM --> WAIT: Serial RX 'S' (+97 steps discard, 2 s delay)
    MISSED --> WAIT: Serial RX 'S' (+97 steps discard, 2 s delay)
```

### Timing & Coil Protection
- **Countdown and alarm blink** use `millis()` so the main loop listens for both button presses and `'S'` serial commands.
- **Short blocking `delay()` calls** remain in discrete transitions: `2000 ms` on startup, `2000 ms` on `'S'`, `300 ms` debounce on D8/D9, and `3000 ms` after dispensing.
- **`apagarMotor()`** forces `D10`–`D13` `LOW` after every move so the 28BYJ-48 coils do not overheat during the 8-hour idle window.
- **Library note:** `pasticat_normal.ino` calls `lcd.begin(16, 2)` (older `LiquidCrystal_I2C` API), while `prototypes/v3_lcd_buzzer_leds.ino` calls `lcd.init()`. When compiling, match the `LiquidCrystal_I2C` fork installed in Arduino IDE.

### Firmware Evolution (`firmware/prototypes/`)
- `v1_motor_test.ino`: 23-line motor test — single button on `D2`, `motor.step(97)` at 10 RPM.
- `v3_lcd_buzzer_leds.ino`: adds `LiquidCrystal_I2C`, buzzer (1 kHz / 500 ms), and status LEDs.
- `pasticat_normal.ino` & `pasticat_demo.ino`: final 4-state machine with bidirectional USB serial (`DOSI_*` / `'S'`), calibration buttons (`D8`/`D9`), and `apagarMotor()`.

---

## 3. USB Serial Protocol (9600 baud)

| Direction | Payload | Trigger | Action |
|---|---|---|---|
| `Arduino -> RPi` | `DOSI_OK\n` | D7 pressed in State 1 | Inserts `"dosi correcta"` in SQLite + Telegram confirmation |
| `Arduino -> RPi` | `ALERTA_OBLIT\n` | Alarm timeout (10 min / 30 s) | Inserts `"oblit"` in SQLite + Telegram alert with inline button `"Ignorar aquesta dosi"` |
| `Arduino -> RPi` | `DOSI_RECUPERADA\n` | D7 pressed in State 3 | Inserts `"dosi recuperada"` in SQLite + Telegram notice |
| `RPi -> Arduino` | `S` (1 byte) | Caregiver taps inline button in Telegram | Sends `'S'` to Arduino; **only if the write succeeds**, logs `"ignorat manualment"` in SQLite |

---

## 4. SQLite Schema & Raspberry Pi Concurrency

Default database path: `/Pastiller/BBDD/pastiller.db` (overridable via `PASTICAT_DB_PATH` in `.env` — loaded by **both** Python scripts).

```sql
CREATE TABLE IF NOT EXISTS historial (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    data_hora TEXT,   -- YYYY-MM-DD HH:MM:SS
    event TEXT        -- 'dosi correcta' | 'oblit' | 'dosi recuperada' | 'ignorat manualment'
);
```

### Hardening Pass Applied to `raspberry/`
1. **`db_lock` and `serial_lock` (`threading.Lock`):** protect shared SQLite connection and `serial.Serial` handle between the serial reader thread and the Telegram polling thread.
2. **Reconnect bug fixed:** checks `arduino is not None and arduino.is_open` before entering the inner read loop (previously a closed handle skipped reconnection).
3. **Honest Telegram skip logging:** verifies `callback_query.message.chat.id == CHAT_ID` and only writes `"ignorat manualment"` if `'S'` was actually transmitted over USB serial.
4. **Configurable `.env`:** `load_dotenv()` added to **both** `escolta_arduino.py` and `servidor_web.py`, plus optional `STARTUP_DELAY_SEC` and `PASTICAT_DB_PATH`.
5. **Dashboard fixes (`index.html`):** case-insensitive badge matching (`|lower`), safe timestamp split, mobile view keeps date visible, and honest `"Auto-refresh 5s"` status pill.

---

## 5. Known Limitations (Honest Audit)

### Firmware (kept verbatim from May 2026 SMX delivery)
1. **16×2 LCD string overflow:** `"PASTILLA OBLIDADA"` (17 chars), `"PREM PER RECUPERAR"` (18 chars), and `"EN 28800 SEGONS   "` (18 chars) exceed 16 columns and truncate on hardware. Raw seconds should also be formatted as `HH:MM:SS`.
2. **Stepper drift:** `2048 / 21 = 97.5238` steps per slot. Moving `97` steps loses `~11` steps (`~1.9°`) per full 21-dose week.
3. **Missing `tempsRef = millis();` after `estat == 2`:** present in the `'S'` handler, omitted after `delay(3000)` in `estat == 2` (causes an immediate 1 s jump on first tick).
4. **`'S'` accepted in State 0 (Waiting):** serial skip command does not guard against `estat == 0`, so it can advance a slot prematurely.
5. **Code duplication:** `pasticat_normal.ino` and `pasticat_demo.ino` duplicate 206 lines instead of sharing one sketch with `#ifdef DEMO_MODE`.
6. **DTR reset & volatile timer:** opening `/dev/ttyACM0` resets the Arduino UNO, wiping the 8-hour `millis()` countdown (no battery-backed DS3231 RTC).
7. **Stepper power draw:** powering `28BYJ-48` from Arduino's `5V` pin over Raspberry Pi USB risks voltage dips; an external `5V` supply is safer.

### Backend & Dashboard
1. **No physical ingestion sensor:** IR drop sensor (`TCRT5000`) was removed after unreliable tests; button press logs dispensing intent, not swallowing.
2. **Full-page refresh:** `index.html` reloads every 5 s via `location.reload()` instead of a JSON API + `fetch()`.
3. **No auth / dev server:** Flask dev server bound to `0.0.0.0:5000` is strictly for isolated LAN demos, not public internet exposure.
4. **Silent exception handling:** Telegram polling still swallows unexpected exceptions instead of using Python `logging`.
