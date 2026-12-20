from flask import Flask, render_template
from dotenv import load_dotenv
import os
import sqlite3

load_dotenv()

DB_PATH = os.getenv("PASTICAT_DB_PATH", "/Pastiller/BBDD/pastiller.db")

# creem l'aplicacio web
app = Flask(__name__)

# funcio per llegir els moviments de la base de dades
def obtenir_historial():
    if not os.path.exists(DB_PATH):
        return []
    try:
        with sqlite3.connect(DB_PATH) as conn:
            cursor = conn.cursor()
            # demanem a la base de dades les ultimes 20 línies ordenades de mes nova a mes vella
            cursor.execute("SELECT id, data_hora, event FROM historial ORDER BY id DESC LIMIT 20")
            return cursor.fetchall()
    except sqlite3.OperationalError:
        return []

# li diem que aixo es el que ha de fer quan algu entra a la pagina principal
@app.route('/')
def index():
    # anem a buscar les dades usant la funcio de dalt
    dades_historial = obtenir_historial()
    
    # enviem aquestes dades a l'arxiu html perque les dibuixi a la pantalla
    return render_template('index.html', historial=dades_historial, dades=dades_historial)

# aixo posa en marxa el servidor web
if __name__ == '__main__':
    # l'obrim a tota la xarxa wifi de casa pel port 5000
    app.run(host='0.0.0.0', port=5000)