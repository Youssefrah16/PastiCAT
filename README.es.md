# PastiCAT — Dispensador Automático de Medicación

[English](README.md) · **Español** · [Català](README.ca.md)

**PastiCAT** es un dispensador IoT funcional de medicación desarrollado por un equipo de 3 estudiantes como **Proyecto Final de CFGM SMR** (*Institut Pla de l'Estany*, Banyoles, Girona — 2025/2026).

Combina control hardware en tiempo real (**Arduino UNO — C++**), servidor local (**Raspberry Pi 3B + Python 3 + SQLite + Flask**), **Bot de Telegram bidireccional** y una **ruleta impresa en 3D de 21 compartimentos** validada con profesorado de cuidados auxiliares de enfermería (*CAI*).

<p align="center">
  <img src="./media/01_final_prototype.jpg" alt="Prototipo final montado de PastiCAT mostrando TOCA PASTILLA!" width="420" />
</p>

> **Notas sobre CAD y vídeo:**
> - Los archivos originales de Fusion 360 (`.f3d`) y `.stl` se perdieron tras un formateo del PC en verano; los planos técnicos y el render de ensamblaje se conservan en [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md).
> - **Vídeo demo (sin audio, 15,7 s):** [Ver `media/demo/pasticat_demo.mp4`](./media/demo/pasticat_demo.mp4) — prototipo real dispensando, notificación en Telegram y panel Flask en vivo.

---

## Problema y Validación Clínica

Las personas mayores polimedicadas se enfrentan a tres problemas concretos: olvidos de dosis, doble toma accidental y falta de visibilidad para sus cuidadores.

Antes de modelar en Fusion 360 construimos una **prueba de concepto en cartón** e hicimos una entrevista de validación con un **docente de CAI (Cuidados Auxiliares de Enfermería)** del instituto. De esa sesión salieron 4 decisiones directas:
- **Alarma fuerte e insistente, limitada a 10 minutos:** clara para usuarios con pérdida auditiva o TV alta, sin molestar a los vecinos si no hay nadie. A los 10 min se silencia y escala la alerta a Telegram.
- **Cero menús para el paciente:** solo LEDs de estado, sonido y un botón de confirmación.
- **Salto remoto de dosis (`'S'`):** permite silenciar la alarma y avanzar la ruleta desde Telegram si la persona ha salido.
- **Plantilla de papel en vez de relieve 3D:** facilita la recarga semanal sin errores y se adapta a cualquier pauta a coste cero.

---

## Arquitectura del Sistema

```mermaid
flowchart LR
    MCU["Arduino UNO (C++)<br/>28BYJ-48 + LCD I2C + LEDs + Buzzer + 3 Botones"]
    RPI["Raspberry Pi 3B (Python 3)<br/>escolta_arduino.py (Serial + Telegram)"]
    DB[("SQLite<br/>PASTICAT_DB_PATH")]
    WEB["Dashboard Flask<br/>servidor_web.py (:5000)"]
    TG["Bot de Telegram<br/>Alertas + botón 'Ignorar dosis'"]

    MCU <-->|"USB Serial 9600 baud (USB-B <-> USB-A)<br/>DOSI_OK / ALERTA_OBLIT / DOSI_RECUPERADA / 'S'"| RPI
    RPI --> DB
    WEB --> DB
    RPI <-->|"HTTPS Bot API"| TG
```

- **Arquitectura detallada, máquina de estados, protocolo serie y lista honesta de bugs (EN):** [`docs/architecture.md`](./docs/architecture.md)
- **Pinout, esquema lógico de cableado, planos CAD y presupuesto real (EN):** [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md)

### Decisiones Técnicas Clave
- **Separación en dos placas:** Arduino gestiona el hardware en tiempo real en C++; Raspberry Pi gestiona Linux, SQLite, red y Telegram.
- **Protección térmica del motor:** `apagarMotor()` pone `D10`–`D13` a `LOW` tras cada movimiento para que el `28BYJ-48` no se sobrecaliente durante las 8 h de espera.
- **Rampa anti-atascos:** salida trapezoidal (`50 mm` arriba → `60 mm` abajo, radios `R32`) para evitar que las pastillas se crucen.
- **Disciplina de presupuesto:** estimación inicial de **63,98 €**; tras recortar la pantalla 7" DSI, la powerbank, el teclado 4×4 y el sensor IR poco fiable —y reutilizar hardware del instituto y madera sobrante— el gasto real quedó **por debajo de 20 €**.

---

## Recorrido Visual

| Boceto inicial en libreta | Prototipo de validación en cartón |
|---|---|
| ![Boceto inicial](./media/02_initial_sketch.jpg) | ![Prototipo de cartón abierto](./media/03_cardboard_prototype_open.jpg) |

| Ensamblaje en Fusion 360 (layout inicial) | Esquema lógico de cableado |
|---|---|
| ![Ensamblaje CAD](./media/04_cad_assembly.png) | ![Esquema de cableado](./media/wiring_schematic.svg) |

| Plano de la ruleta (`Ø185`, `21 × 17,14°`) | Plano de la rampa anti-atascos (`50 → 60 mm`) |
|---|---|
| ![Plano ruleta](./media/06_blueprint_carousel.png) | ![Plano rampa](./media/09_blueprint_ramp.png) |

*Nota: En la caja final de madera (`01_final_prototype.jpg`), los 3 LEDs van a la izquierda y se montó un pulsador amarillo compacto en vez del botón arcade de 60 mm previsto inicialmente.*

---

## Estructura del Repositorio

```text
PastiCAT/
├── firmware/
│   ├── pasticat_normal/pasticat_normal.ino   # Firmware SMR original en C++ (8h · alarma 10 min)
│   ├── pasticat_demo/pasticat_demo.ino       # Firmware demo en C++ (15s · alarma 30s)
│   └── prototypes/                           # Evolución histórica (v1 motor, v3 LCD/LEDs)
├── raspberry/
│   ├── escolta_arduino.py                    # Escucha USB serie + bot Telegram + SQLite
│   ├── servidor_web.py                       # Servidor web Flask (puerto 5000)
│   └── templates/index.html                  # Dashboard web responsive
├── docs/
│   ├── architecture.md                       # Arquitectura, FSM, protocolo y bugs conocidos
│   └── hardware_and_3d.md                    # Pinout, cotas CAD reales y presupuesto
├── media/                                    # 8 imágenes/planos curados + esquema SVG + vídeo demo mudo
├── .env.example                              # Plantilla de token, chat ID y ruta SQLite
├── requirements.txt
└── LICENSE                                   # MIT
```

---

## Arranque Rápido

### 1. Arduino UNO (C++)
1. Abre [`firmware/pasticat_normal/pasticat_normal.ino`](./firmware/pasticat_normal/pasticat_normal.ino) (o `pasticat_demo.ino` para pruebas rápidas) en **Arduino IDE**.
2. Instala `LiquidCrystal_I2C` (dirección `0x27`, 16×2); `Wire` y `Stepper` ya vienen incluidas.
3. Cablea según [`docs/hardware_and_3d.md`](./docs/hardware_and_3d.md) y sube el código.

### 2. Raspberry Pi (Python 3 + SQLite + Flask)
```bash
git clone https://github.com/Youssefrah16/PastiCAT.git
cd PastiCAT

python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt

cp .env.example .env
# Configura TELEGRAM_BOT_TOKEN, TELEGRAM_CHAT_ID y opcionalmente PASTICAT_DB_PATH y STARTUP_DELAY_SEC

python3 raspberry/escolta_arduino.py   # Demonio Serial + Telegram
python3 raspberry/servidor_web.py      # Dashboard en http://<IP_PI>:5000
```

---

## Revisión y Correcciones Post-SMR

El firmware Arduino C++ se conserva **tal cual se entregó en mayo de 2026** (sus bugs conocidos están documentados con transparencia en [`docs/architecture.md`](./docs/architecture.md#5-known-limitations-honest-audit)). En la parte de Raspberry Pi apliqué un pase focalizado de mejora:

- **Fix de badges y fecha en móvil (`index.html`):** la plantilla comprobaba mayúsculas (`'Correcta'`, `'Oblit'`, `'Recuperada'`, `'Ignorat'`) mientras Python inserta minúsculas; corregido con `|lower`, parseo seguro de fecha/hora, fecha visible en móvil y badge honesto `"Auto-refresh 5s"`.
- **Bloqueos de hilos y reconexión (`escolta_arduino.py`):** añadidos `db_lock`/`serial_lock` (`threading.Lock`), arreglado el fallo de reconexión si el puerto estaba cerrado (`arduino is not None and arduino.is_open`), validación de `chat.id` en Telegram, log de `"ignorat manualment"` solo si `'S'` se envía de verdad, *timeouts* HTTP, `time.sleep(0.1)` en espera y `errors='ignore'` al decodificar.
- **Carga de `.env` en ambos scripts Python:** añadido `load_dotenv()` y `PASTICAT_DB_PATH` en **ambos** (`escolta_arduino.py` y `servidor_web.py`), además de `STARTUP_DELAY_SEC` opcional y control si la BD aún no existe.

---

## Qué Mejoraría Hoy (Perspectiva de 1.º DAM)

1. **Unificar firmware y corregir bugs de LCD/tiempo:** fusionar `pasticat_normal.ino` y `pasticat_demo.ino` con `#ifdef DEMO_MODE`, acortar mensajes a 16 columnas (y formatear `HH:MM:SS`), limitar `'S'` a estados de alarma/olvido, añadir `tempsRef = millis();` tras dispensar e incorporar un **RTC DS3231** para sobrevivir a cortes de luz o resets DTR.
2. **Corregir la deriva del motor:** `2048 / 21 = 97,52` pasos pierde ~11 pasos (~1,9°) por semana; usaría un **acumulador fraccional** (`97`/`98` alternos) y un **sensor Hall de *homing*** en la casilla 0.
3. **API y seguridad:** añadir `GET /api/events` + `fetch()` en vez de `location.reload()`, autenticación básica, tablas separadas de pautas/tomas y fuente externa de 5V dedicada para el motor.
4. **Operación y tests:** sustituir `crontab` por servicios `systemd` + `logging` estructurado, y añadir tests con `pytest` mockeando serial y Telegram.

---

## Rol en el Equipo y Licencia

Desarrollado por un equipo de 3 estudiantes en *Institut Pla de l'Estany* (CFGM SMR, 2025/2026):
- **Youssef Rahmouni** — Desarrollo técnico (equipo de 3): arquitectura, electrónica y cableado, firmware Arduino C++, configuración Linux en Raspberry Pi, demonio Python/SQLite/Telegram y dashboard Flask.
- **2 compañeros** — Coordinación Scrum/Kanban, modelado 3D en Fusion 360, documentación, prototipado y ensamblaje físico. *(En las semanas finales de entrega, todos colaboramos en hardware, madera e integración. Los nombres personales de los compañeros se omiten por privacidad.)*

Licencia **MIT** — consulta [`LICENSE`](./LICENSE).
