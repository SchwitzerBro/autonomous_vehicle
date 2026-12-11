import json
import queue
import threading
import time
import tkinter as tk
from collections import deque
from tkinter import ttk
from urllib.request import urlopen

import matplotlib
matplotlib.use("TkAgg")
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from matplotlib.figure import Figure

POLL_S = 0.2       # Status 5x pro Sekunde abfragen
TIMEOUT_S = 1.0
HISTORY = 300      # Punkte im Plot (bei 5 Hz = 60 s)


def fetch(ip, path):
    """GET an den Pico. Gibt ein dict zurück oder None bei Verbindungsfehler."""
    try:
        with urlopen(f"http://{ip}{path}", timeout=TIMEOUT_S) as r:
            text = r.read().decode().strip()
    except Exception:
        return None
    try:
        data = json.loads(text)
        return data if isinstance(data, dict) else {"state": text}
    except ValueError:
        return {"state": text}      # Klartext-Antwort (aktueller Pico-Stand)


class App:
    def __init__(self, root):
        self.root = root
        root.title("Roboter-Steuerung")

        self.ip = ""
        self.poll_thread = None
        self.q = queue.Queue()
        self.t0 = time.time()
        self.ts = deque(maxlen=HISTORY)
        self.dist = deque(maxlen=HISTORY)
        self.speed = deque(maxlen=HISTORY)

        # --- Verbindung ---
        top = ttk.Frame(root, padding=8)
        top.pack(fill="x")
        ttk.Label(top, text="Pico-IP:").pack(side="left")
        self.ip_entry = ttk.Entry(top, width=16)
        self.ip_entry.insert(0, "192.168.4.1")
        self.ip_entry.pack(side="left", padx=5)
        ttk.Button(top, text="Verbinden", command=self.connect).pack(side="left")

        # --- Steuerung ---
        ctrl = ttk.Frame(root, padding=8)
        ctrl.pack(fill="x")
        ttk.Button(ctrl, text="Start", command=lambda: self.send("/start")).pack(side="left", padx=4)
        ttk.Button(ctrl, text="Stopp", command=lambda: self.send("/stop")).pack(side="left", padx=4)

        # --- Anzeige ---
        info = ttk.Frame(root, padding=8)
        info.pack(fill="x")
        self.conn_var = tk.StringVar(value="nicht verbunden")
        self.state_var = tk.StringVar(value="-")
        self.dist_var = tk.StringVar(value="-")
        self.speed_var = tk.StringVar(value="-")
        for row, (name, var) in enumerate([
            ("Verbindung:", self.conn_var),
            ("Zustand:", self.state_var),
            ("Abstand:", self.dist_var),
            ("Geschwindigkeit:", self.speed_var),
        ]):
            ttk.Label(info, text=name).grid(row=row, column=0, sticky="w")
            ttk.Label(info, textvariable=var, font=("Arial", 11, "bold")).grid(
                row=row, column=1, sticky="w", padx=10)

        # --- Plot ---
        fig = Figure(figsize=(6, 4), tight_layout=True)
        self.ax_d = fig.add_subplot(211)
        self.ax_v = fig.add_subplot(212, sharex=self.ax_d)
        self.ax_d.set_ylabel("Abstand [mm]")
        self.ax_v.set_ylabel("Geschw. [mm/s]")
        self.ax_v.set_xlabel("Zeit [s]")
        (self.line_d,) = self.ax_d.plot([], [])
        (self.line_v,) = self.ax_v.plot([], [])
        self.ax_d.grid(True)
        self.ax_v.grid(True)
        self.canvas = FigureCanvasTkAgg(fig, master=root)
        self.canvas.get_tk_widget().pack(fill="both", expand=True)

        root.after(100, self.drain)

    # ---------- Netzwerk (in Threads) ----------
    def connect(self):
        self.ip = self.ip_entry.get().strip()
        if self.poll_thread is None:
            self.poll_thread = threading.Thread(target=self.poll_loop, daemon=True)
            self.poll_thread.start()

    def poll_loop(self):
        while True:
            data = fetch(self.ip, "/status")
            self.q.put((time.time() - self.t0, data))
            time.sleep(POLL_S)

    def send(self, path):
        threading.Thread(target=fetch, args=(self.ip, path), daemon=True).start()

    # ---------- GUI (nur im Hauptthread) ----------
    def drain(self):
        changed = False
        while True:
            try:
                t, data = self.q.get_nowait()
            except queue.Empty:
                break
            self.handle(t, data)
            changed = True
        if changed:
            self.redraw()
        self.root.after(100, self.drain)

    def handle(self, t, data):
        if data is None:
            self.conn_var.set("keine Verbindung")
            self.state_var.set("-")
            return
        self.conn_var.set("verbunden")
        self.state_var.set(str(data.get("state", "?")))
        d = data.get("distance_mm")
        v = data.get("speed_mm_s")
        if d is not None and v is not None:
            self.dist_var.set(f"{d} mm")
            self.speed_var.set(f"{v} mm/s")
            self.ts.append(t)
            self.dist.append(d)
            self.speed.append(v)

    def redraw(self):
        self.line_d.set_data(self.ts, self.dist)
        self.line_v.set_data(self.ts, self.speed)
        for ax in (self.ax_d, self.ax_v):
            ax.relim()
            ax.autoscale_view()
        self.canvas.draw_idle()


root = tk.Tk()
App(root)
root.mainloop()