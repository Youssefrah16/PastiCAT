# PastiCAT — Dispensador Automàtic de Medicació

[English](README.md) · [Español](README.es.md) · **Català**

**PastiCAT** és un dispensador IoT funcional de medicació desenvolupat per un equip de 3 estudiants com a **Projecte Final de CFGM SMX** (*Institut Pla de l'Estany*, Banyoles, Girona — 2025/2026).

Combina control hardware en temps real (**Arduino UNO — C++**), servidor local (**Raspberry Pi 3B + Python 3 + SQLite + Flask**), **Bot de Telegram bidireccional** i una **ruleta impresa en 3D de 21 compartiments** validada amb professorat de cures auxiliars d'infermeria (*CAI*).

<p align="center">
  <img src="./media/01_final_prototype.jpg" alt="Prototip final muntat de PastiCAT mostrant TOCA PASTILLA!" width="420" />
</p>

> **Notes sobre CAD i vídeo:**
> - Els fitxers originals de Fusion 360 (`.f3d`) i `.stl` es van perdre després d'un formatat del PC a l'estiu; els plànols tècnics i el render d'assemblatge es conserven a [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md).
> - **Vídeo demo (sense àudio, 15,7 s):** [Veure `media/demo/pasticat_demo.mp4`](./media/demo/pasticat_demo.mp4) — prototip real dispensant, notificació a Telegram i panell Flask en directe.

---

## Problema i Validació Clínica

Les persones grans polimedicades s'enfronten a tres problemes concrets: oblits de dosis, doble presa accidental i falta de visibilitat per als cuidadors.

Abans de modelar al Fusion 360 vam construir una **prova de concepte de cartró** i vam fer una entrevista de validació amb un **docent de CAI (Cures Auxiliars d'Infermeria)** de l'institut. D'aquella sessió van sortir 4 decisions directes:
- **Alarma forta i insistent, limitada a 10 minuts:** clara per a usuaris amb pèrdua auditiva o TV alta, sense molestar els veïns si no hi ha ningú. Als 10 min se silencia i escala l'alerta a Telegram.
- **Zero menús per al pacient:** només LEDs d'estat, so i un botó de confirmació.
- **Salt remot de dosi (`'S'`):** permet silenciar l'alarma i avançar la ruleta des de Telegram si la persona ha sortit.
- **Plantilla de paper en lloc de relleu 3D:** facilita la recàrrega setmanal sense errors i s'adapta a qualsevol pauta a cost zero.

---

## Arquitectura del Sistema

```mermaid
flowchart LR
    MCU["Arduino UNO (C++)<br/>28BYJ-48 + LCD I2C + LEDs + Buzzer + 3 Botons"]
    RPI["Raspberry Pi 3B (Python 3)<br/>escolta_arduino.py (Serial + Telegram)"]
    DB[("SQLite<br/>PASTICAT_DB_PATH")]
    WEB["Dashboard Flask<br/>servidor_web.py (:5000)"]
    TG["Bot de Telegram<br/>Alertes + botó 'Ignorar dosi'"]

    MCU <-->|"USB Serial 9600 baud (USB-B <-> USB-A)<br/>DOSI_OK / ALERTA_OBLIT / DOSI_RECUPERADA / 'S'"| RPI
    RPI --> DB
    WEB --> DB
    RPI <-->|"HTTPS Bot API"| TG
```

- **Arquitectura detallada, màquina d'estats, protocol sèrie i llista honesta de bugs (EN):** [`docs/architecture.md`](./docs/architecture.md)
- **Pinout, esquema lògic de cablejat, plànols CAD i pressupost real (EN):** [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md)

### Decisions Tècniques Clau
- **Separació en dues plaques:** Arduino gestiona el hardware en temps real en C++; Raspberry Pi gestiona Linux, SQLite, xarxa i Telegram.
- **Protecció tèrmica del motor:** `apagarMotor()` posa `D10`–`D13` a `LOW` després de cada moviment perquè el `28BYJ-48` no es sobreescalfi durant les 8 h d'espera.
- **Rampa anti-encallaments:** sortida trapezoidal (`50 mm` a dalt → `60 mm` a baix, radis `R32`) per evitar que les pastilles es travessin.
- **Disciplina de pressupost:** estimació inicial de **63,98 €**; després de retallar la pantalla de 7" DSI, la powerbank, el teclat 4×4 i el sensor IR poc fiable —i reutilitzar hardware de l'institut i fusta sobrant— la despesa real va quedar **per sota de 20 €**.

---

## Recorregut Visual

| Esbós inicial en llibreta | Prototip de validació en cartró |
|---|---|
| ![Esbós inicial](./media/02_initial_sketch.jpg) | ![Prototip de cartró obert](./media/03_cardboard_prototype_open.jpg) |

| Assemblatge al Fusion 360 (layout inicial) | Esquema lògic de cablejat |
|---|---|
| ![Assemblatge CAD](./media/04_cad_assembly.png) | ![Esquema de cablejat](./media/wiring_schematic.svg) |

| Plànol de la ruleta (`Ø185`, `21 × 17,14°`) | Plànol de la rampa anti-encallaments (`50 → 60 mm`) |
|---|---|
| ![Plànol ruleta](./media/06_blueprint_carousel.png) | ![Plànol rampa](./media/09_blueprint_ramp.png) |

*Nota: A la caixa final de fusta (`01_final_prototype.jpg`), els 3 LEDs van a l'esquerra i s'hi va muntar un polsador groc compacte en lloc del botó arcade de 60 mm previst inicialment.*

---

## Estructura del Repositori

```text
PastiCAT/
├── firmware/
│   ├── pasticat_normal/pasticat_normal.ino   # Firmware SMX original en C++ (8h · alarma 10 min)
│   ├── pasticat_demo/pasticat_demo.ino       # Firmware demo en C++ (15s · alarma 30s)
│   └── prototypes/                           # Evolució històrica (v1 motor, v3 LCD/LEDs)
├── raspberry/
│   ├── escolta_arduino.py                    # Escolta USB sèrie + bot Telegram + SQLite
│   ├── servidor_web.py                       # Servidor web Flask (port 5000)
│   └── templates/index.html                  # Dashboard web responsive
├── docs/
│   ├── architecture.md                       # Arquitectura, FSM, protocol i bugs coneguts
│   └── hardware_and_3d.md                    # Pinout, cotes CAD reals i pressupost
├── media/                                    # 8 imatges/plànols curats + esquema SVG + vídeo demo mut
├── .env.example                              # Plantilla de token, chat ID i ruta SQLite
├── requirements.txt
└── LICENSE                                   # MIT
```

---

## Inici Ràpid

### 1. Arduino UNO (C++)
1. Obre [`firmware/pasticat_normal/pasticat_normal.ino`](./firmware/pasticat_normal/pasticat_normal.ino) (o `pasticat_demo.ino` per a proves ràpides) amb **Arduino IDE**.
2. Instal·la `LiquidCrystal_I2C` (adreça `0x27`, 16×2); `Wire` i `Stepper` ja venen incloses.
3. Cableja seguint [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md) i puja el codi.

### 2. Raspberry Pi (Python 3 + SQLite + Flask)
```bash
git clone https://github.com/Youssefrah16/PastiCAT.git
cd PastiCAT

python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt

cp .env.example .env
# Configura TELEGRAM_BOT_TOKEN, TELEGRAM_CHAT_ID i opcionalment PASTICAT_DB_PATH i STARTUP_DELAY_SEC

python3 raspberry/escolta_arduino.py   # Dimoni Serial + Telegram
python3 raspberry/servidor_web.py      # Dashboard a http://<IP_PI>:5000
```

---

## Revisió i Correccions Post-SMX

El firmware Arduino C++ es conserva **tal com es va lliurar el maig del 2026** (els seus bugs coneguts estan documentats amb transparència a [`docs/architecture.md`](./docs/architecture.md#5-known-limitations-honest-audit)). A la part de Raspberry Pi vaig aplicar un passi focalitzat de millora:

- **Fix de badges i data en mòbil (`index.html`):** la plantilla comprovava majúscules (`'Correcta'`, `'Oblit'`, `'Recuperada'`, `'Ignorat'`) mentre Python desa minúscules; corregit amb `|lower`, separació segura de data/hora, data visible en mòbil i badge honest `"Auto-refresh 5s"`.
- **Bloquejos de fils i reconnexió (`escolta_arduino.py`):** afegits `db_lock`/`serial_lock` (`threading.Lock`), arreglat el bug de reconnexió si el port era tancat (`arduino is not None and arduino.is_open`), validació de `chat.id` a Telegram, registre de `"ignorat manualment"` només si `'S'` s'envia realment, *timeouts* HTTP, `time.sleep(0.1)` en espera i `errors='ignore'` en decodificar.
- **Càrrega de `.env` en tots dos scripts Python:** afegit `load_dotenv()` i `PASTICAT_DB_PATH` a **tots dos** (`escolta_arduino.py` i `servidor_web.py`), més `STARTUP_DELAY_SEC` opcional i control si la BD encara no existeix.

---

## Què Milloraria Avui (Perspectiva de 1r de DAM)

1. **Unificar firmware i corregir bugs de LCD/temps:** fusionar `pasticat_normal.ino` i `pasticat_demo.ino` amb `#ifdef DEMO_MODE`, escurçar missatges a 16 columnes (i formatar `HH:MM:SS`), limitar `'S'` a estats d'alarma/oblit, afegir `tempsRef = millis();` després de dispensar i incorporar un **RTC DS3231** per resistir talls de llum o resets DTR.
2. **Corregir la deriva del motor:** `2048 / 21 = 97,52` passos perd ~11 passos (~1,9°) per setmana; faria servir un **acumulador fraccional** (`97`/`98` alterns) i un **sensor Hall de *homing*** a la casella 0.
3. **API i seguretat:** afegir `GET /api/events` + `fetch()` en lloc de `location.reload()`, autenticació bàsica, taules separades de pautes/preses i font externa de 5V dedicada per al motor.
4. **Operació i tests:** substituir `crontab` per serveis `systemd` + `logging` estructurat, i afegir tests amb `pytest` simulant sèrie i Telegram.

---

## Rol a l'Equip i Llicència

Desenvolupat per un equip de 3 estudiants a l'*Institut Pla de l'Estany* (CFGM SMX, 2025/2026):
- **Youssef Rahmouni** — Desenvolupament tècnic (equip de 3): arquitectura, electrònica i cablejat, firmware Arduino C++, configuració Linux a la Raspberry Pi, dimoni Python/SQLite/Telegram i dashboard Flask.
- **2 companys** — Coordinació Scrum/Kanban, modelatge 3D al Fusion 360, documentació, prototipatge i assemblatge físic. *(Durant les setmanes finals de lliurament, tots vam col·laborar en hardware, fusta i integració. Els noms personals dels companys s'ometen per privadesa.)*

Llicència **MIT** — consulta [`LICENSE`](./LICENSE).
