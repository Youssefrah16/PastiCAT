import serial
import sqlite3
import time
import requests
import os
import json
import threading
from datetime import datetime
from dotenv import load_dotenv

load_dotenv()

# optional boot delay on Raspberry Pi so network is up before connecting to Telegram
STARTUP_DELAY_SEC = int(os.getenv("STARTUP_DELAY_SEC", "10"))
if STARTUP_DELAY_SEC > 0:
    time.sleep(STARTUP_DELAY_SEC)

# dades de telegram per poder enviar missatges al mobil del familiar
TOKEN = os.getenv("TELEGRAM_BOT_TOKEN", "YOUR_TELEGRAM_BOT_TOKEN")
CHAT_ID = os.getenv("TELEGRAM_CHAT_ID", "YOUR_TELEGRAM_CHAT_ID")
DB_PATH = os.getenv("PASTICAT_DB_PATH", "/Pastiller/BBDD/pastiller.db")

offset_telegram = 0
arduino = None
db_lock = threading.Lock()
serial_lock = threading.Lock()

def registrar_event(data_hora, event):
    with db_lock:
        cursor.execute(
            "INSERT INTO historial (data_hora, event) VALUES (?, ?)",
            (data_hora, event),
        )
        conn.commit()

# funcio per enviar missatges de text al mobil
def enviar_telegram(missatge, mostrar_botons=False):
    url = f"https://api.telegram.org/bot{TOKEN}/sendMessage"
    dades = {"chat_id": CHAT_ID, "text": missatge}
    
    # si hi ha un oblit, afegim un boto sota el missatge per poder saltar la pastilla
    if mostrar_botons:
        botons = {
            "inline_keyboard": [
                [{"text": "Ignorar aquesta dosi", "callback_data": "saltar"}]
            ]
        }
        dades["reply_markup"] = json.dumps(botons)
        
    try:
        requests.post(url, data=dades, timeout=10)
    except requests.RequestException:
        pass # si falla internet un moment, no fem res per evitar que peti el programa

# funcio que funciona de fons vigilant si el familiar toca el boto al mobil
def escoltar_telegram():
    global offset_telegram, arduino
    while True:
        try:
            # preguntem a telegram si hi ha novetats
            url = f"https://api.telegram.org/bot{TOKEN}/getUpdates?offset={offset_telegram}&timeout=5"
            resposta = requests.get(url, timeout=15).json()
            
            if resposta.get("ok"):
                for update in resposta["result"]:
                    # marquem el missatge per no llegir-lo dues vegades
                    offset_telegram = update["update_id"] + 1
                    
                    # mirem si efectivament han clicat algun boto
                    if "callback_query" in update:
                        cb = update["callback_query"]
                        msg_chat_id = str(cb.get("message", {}).get("chat", {}).get("id", ""))
                        if msg_chat_id != str(CHAT_ID):
                            continue

                        dades_boto = cb["data"]
                        id_callback = cb["id"]
                        
                        # avisem a telegram que ja hem vist el clic perque no es quedi carregant
                        requests.get(
                            f"https://api.telegram.org/bot{TOKEN}/answerCallbackQuery",
                            params={"callback_query_id": id_callback},
                            timeout=10,
                        )
                        ara = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                        
                        # si el boto que han clicat es el de saltar
                        if dades_boto == "saltar":
                            sent = False
                            with serial_lock:
                                if arduino is not None and arduino.is_open:
                                    arduino.write(b'S')
                                    sent = True
                                    print(f"[{ara}] ordre saltar enviada a l'arduino.")

                            if sent:
                                registrar_event(ara, "ignorat manualment")
                                enviar_telegram("dosi ignorada. ordre enviada a la maquina.")
                            else:
                                enviar_telegram("error: l'arduino no esta connectat; dosi no saltada.")
        except Exception:
            pass
        
        # esperem una mica abans de tornar a preguntar a telegram
        time.sleep(2)

# preparem la carpeta on es guardara la base de dades
os.makedirs(os.path.dirname(DB_PATH) or ".", exist_ok=True)

# obrim la base de dades on guardarem tot (protegida amb db_lock entre fils)
conn = sqlite3.connect(DB_PATH, check_same_thread=False)
cursor = conn.cursor()

# creem la taula per guardar la informacio si es el primer cop que s'obre
with db_lock:
    cursor.execute('''
        CREATE TABLE IF NOT EXISTS historial (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            data_hora TEXT,
            event TEXT
        )
    ''')
    conn.commit()

# engeguem la vigilancia de telegram en un fil separat que funciona de fons
fil_telegram = threading.Thread(target=escoltar_telegram, daemon=True)
fil_telegram.start()

# llista dels ports usb on normalment es connecta l'arduino a linux
ports = ['/dev/ttyACM0', '/dev/ttyACM1', '/dev/ttyUSB0']

# bucle principal que sempre escolta el que l'arduino envia pel cable
while True:
    try:
        # busquem el cable de l'arduino i ens hi connectem
        with serial_lock:
            if arduino is None or not arduino.is_open:
                for p in ports:
                    try:
                        arduino = serial.Serial(p, 9600, timeout=1)
                        print(f"connectat al port: {p}")
                        break
                    except serial.SerialException:
                        continue

        # si no el trobem o no esta obert, esperem i ho tornem a intentar
        with serial_lock:
            connected = arduino is not None and arduino.is_open
        if not connected:
            time.sleep(3)
            continue

        time.sleep(2)

        while True:
            # si l'arduino ens diu alguna cosa pel cable
            linia = None
            with serial_lock:
                if arduino is not None and arduino.is_open and arduino.in_waiting > 0:
                    linia = arduino.readline().decode('utf-8', errors='ignore').strip()

            if linia:
                ara = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                
                # si el text diu que s'ho ha pres be
                if linia == "DOSI_OK":
                    registrar_event(ara, "dosi correcta")
                    enviar_telegram(f"l'avi ha pres la pastilla a la seva hora ({ara}).")
                    
                # si el text diu que l'avi no s'ha pres la pastilla
                elif linia == "ALERTA_OBLIT":
                    registrar_event(ara, "oblit")
                    enviar_telegram("alerta: l'avi no ha pres la pastilla!", mostrar_botons=True)
                    
                # si l'avi se la pren mes tard
                elif linia == "DOSI_RECUPERADA":
                    registrar_event(ara, "dosi recuperada")
                    enviar_telegram(f"avis: s'havia oblidat pero se l'ha pres ara ({ara}).")
            else:
                time.sleep(0.1)
                
    # si el cable usb es desconnecta sense voler
    except (serial.SerialException, OSError):
        with serial_lock:
            if arduino:
                arduino.close()
                arduino = None
        time.sleep(2)
        
    # si nosaltres mateixos parem el programa a ma
    except KeyboardInterrupt:
        with serial_lock:
            if arduino:
                arduino.close()
        with db_lock:
            conn.close()
        raise SystemExit(0)