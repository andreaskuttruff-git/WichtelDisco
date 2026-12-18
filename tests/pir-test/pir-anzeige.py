# PIR-Anzeige: großes Fenster, grün = Bewegung, grau = ruhig, Piepton beim Auslösen.
# Läuft zusammen mit dem Test-Sketch pir-test.ino (serielle Meldungen "BEWEGUNG" / "ruhig").
# Start:  python pir-anzeige.py [COM-Port]     Beenden: Fenster schließen oder Esc
import sys, time, threading, tkinter as tk
import serial

PORT = sys.argv[1] if len(sys.argv) > 1 else "COM4"

try:
    import winsound
    def beep(): winsound.Beep(1500, 150)
except ImportError:
    def beep(): pass

root = tk.Tk()
root.title("Bewegungsmelder")
root.geometry("900x500")
root.configure(bg="#555555")
big = tk.Label(root, text="warte …", font=("Segoe UI", 110, "bold"), fg="white", bg="#555555")
big.pack(expand=True, fill="both")
small = tk.Label(root, text="", font=("Segoe UI", 22), fg="white", bg="#555555")
small.pack(pady=20)
root.bind("<Escape>", lambda e: root.destroy())

count = 0
since = time.time()

def show(moving):
    global count, since
    since = time.time()
    if moving:
        count += 1
        color, text = "#1D9E3A", "BEWEGUNG"
        beep()
    else:
        color, text = "#555555", "ruhig"
    for w in (root, big, small):
        w.configure(bg=color)
    big.configure(text=text)

def tick():
    small.configure(text=f"seit {time.time() - since:4.0f} s   ·   Auslösungen: {count}")
    root.after(500, tick)

def reader():
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = PORT, 115200, 0.2
    s.dtr = s.rts = False          # ESP32 nicht neu starten
    s.open()
    buf = b""
    while True:
        buf += s.read(256)
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            line = line.decode("utf-8", "replace")
            if "BEWEGUNG" in line:
                root.after(0, show, True)
            elif "ruhig" in line:
                root.after(0, show, False)

threading.Thread(target=reader, daemon=True).start()
tick()
root.mainloop()
