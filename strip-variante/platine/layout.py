"""Platine für die Strip-Variante der WichtelDisko: Bauteile platzieren und Leiterbahnen verlegen.
Ansicht immer von oben (Bestückungsseite), x nach rechts, y nach unten, Maße in mm.
Signale liegen unten, oben ist Massefläche. Braucht: pip install numpy shapely matplotlib"""
import heapq, math
import numpy as np
G = 2.54
W, H = 87.3, 65.0
Y0 = 7.62                                   # Reihe 0 = oberste ESP32-Pins
X = lambda c: c * G
Y = lambda r: Y0 + r * G

class Pad:
    def __init__(s, ref, pin, c, r, net, d=1.8, drill=1.0, oval=0):
        s.ref, s.pin, s.x, s.y, s.net, s.d, s.drill, s.oval = ref, pin, X(c), Y(r), net, d, drill, oval
    def cap(s):                             # Kapsel: x1,y1,x2,y2,Radius
        o = s.oval / 2
        return (s.x - o, s.y, s.x + o, s.y, s.d / 2)

pads, teile = [], []                        # teile: (ref, wert, art, geometrie)
def pad(*a, **k): pads.append(Pad(*a, **k))

# --- ESP32 DevKitC V4: Antenne oben, USB unten. Rechte Reihe doppelt: 22,86 und 25,4 mm
CL, CR = 14, 23
links = ["3V3","EN","VP","VN","34","35","32","33","25","26","27","14","12","GND","13","SD2","SD3","CMD","5V"]
rechts = ["GND","23","22","TX","RX","21","GND","19","18","5","17","16","4","0","2","15","SD1","SD0","CLK"]
def espnet(p, k):
    if p == "GND": return "GND"
    if p == "5V": return "5V"
    if p == "3V3": return "3V3"
    if p == "VP": return "MICE"
    if p == "VN": return "TON"
    if p == "13": return "PIR"
    if p in ("34","25","19","17","16"): return f"IO{p}"
    return f"NC_{k}"
for i, p in enumerate(links):  pad("U1", p, CL, i, espnet(p, f"L{i}"), d=1.5, oval=.6)
for i, p in enumerate(rechts):
    for n in (0, 1): pad("U1", p, CR + n, i, espnet(p, f"R{i}{n}"), d=1.5, oval=.3)

# --- Stromweg: Buchse J5 -> Sicherung F1 (oder Drahtbrücke) -> Diode D2 -> Elko C2 -> Strip J1
J5 = ["CC","GND","D+","D-","VIN"]            # Drähte der USB-C-Buchse
for i, n in enumerate(J5): pad("J5", "V" if n == "VIN" else "G" if n == "GND" else n, 4 + i, 20, n, d=1.9, drill=1.1)
for i, n in enumerate(J5[1:]): pad("J6", "V" if n == "VIN" else "G" if n == "GND" else n, 5 + i, 17, n, d=1.9, drill=1.1)
pad("F1", 1, 8, 14.5, "VIN", d=2.2, drill=1.1); pad("F1", 2, 8, 12.5, "VF", d=2.2, drill=1.1)
pad("D2", "A", 8, 10, "VF", d=3.0, drill=1.5); pad("D2", "K", 8, 4, "VSTRIP", d=3.0, drill=1.5)
pad("C2", "+", 5, 2, "VSTRIP", d=2.0); pad("C2", "-", 3, 2, "GND", d=2.0)
pad("C2", "-ax", 3, 4.5, "GND", d=2.0)     # für axialen Elko, stehend: oberer Draht (Minus) außen herunter
for i, (p, n) in enumerate((("+5V","VSTRIP"),("DIN","DIN"),("GND","GND"))): pad("J1", p, 3, 7 + i, n)
for ref, wert, c1, r1, c2, r2, a, b in (("R1","330",11,5,11,9,"DIN","IO25"), ("R2","5k1",2.5,16,2.5,12,"CC","GND"), ("R3","10k",4.5,15,4.5,11,"CC","IO34"),
                                        ("R8","100k",12.6,-1,12.6,3,"3V3","TON"), ("R9","100k",6.8,1.7,10.8,1.7,"GND","TON"), ("R10","10k",7,-1,11,-1,"MIC","MICE")):
    pad(ref, 1, c1, r1, a); pad(ref, 2, c2, r2, b); teile.append((ref, wert, "R", (c1, min(r1, r2), c2, max(r1, r2))))
teile += [("F1", "PTC 1,6A", "F", (8, 13.5)), ("D2", "1N5401", "D", (8, 10, 8, 4)), ("C2", "1000µ", "C", (4, 2), 5.0)]

# --- DFPlayer Mini, um 90 Grad gedreht: SD-Karte zeigt nach rechts zur Platinenkante
PC, PR = 26, 1
oben = [("BUSY","BUSY"),("USB-",0),("USB+",0),("ADK2",0),("ADK1",0),("IO2",0),("GND","GND"),("IO1",0)]
unten = [("VCC","VDF"),("RX","RX"),("TX","TX"),("DACR",0),("DACL","DACL"),("SPK1","SPK1"),("GND","GND"),("SPK2","SPK2")]
for i, (p, n) in enumerate(oben):  pad("U2", p, PC + i, PR, n or f"NC_DO{i}")
for i, (p, n) in enumerate(unten): pad("U2", p, PC + i, PR + 7, n or f"NC_DU{i}")
for ref, c, r1, r2, a, b in (("R4", 25, 2, 6, "BUSY", "IO19"), ("R5", 27, 10, 14, "RX", "IO17"), ("R6", 29, 10, 14, "TX", "IO16")):
    pad(ref, 1, c, r1, a); pad(ref, 2, c, r2, b); teile.append((ref, "1k", "R", (c, r1, c, r2)))
# Tonmessung: DAC_L -> R7 -> C3 (unter dem DFPlayer) -> GPIO 39 (VN), dort R8/R9 und C4
pad("R7", 1, 32, 5, "DACL"); pad("R7", 2, 28, 5, "TONA"); teile.append(("R7", "10k", "R", (28, 5, 32, 5)))
pad("C3", "1", 29, 3.5, "TONA"); pad("C3", "2", 27, 3.5, "TON"); pad("C3", "1ax", 31, 3.5, "TONA"); pad("C4", "1", 10.8, 2.7, "TON"); pad("C4", "2", 9.8, 2.7, "GND"); pad("C4", "2ax", 8.8, 2.7, "GND")
pad("C5", "1", 11, .3, "MICE"); pad("C5", "2", 10, .3, "GND"); pad("C5", "2ax", 9, .3, "GND")          # optionales Mikrofon: J7 -> R10 -> GPIO 36 (VP)
for i, (p, n) in enumerate((("3V3","3V3"),("GND","GND"),("OUT","MIC"))): pad("J7", p, 4 + i, -1, n)
teile += [("C3", "1µF", "K", (27, 3.5, 31, 3.5)), ("C4", "100n", "K", (8.8, 2.7, 10.8, 2.7)), ("C5", "100n", "K", (9, .3, 11, .3))]
pad("D1", "A", 26, 17, "VIN", d=3.0, drill=1.5); pad("D1", "K", 32, 17, "VDF", d=3.0, drill=1.5)
pad("C1", "+", 31, 13, "VDF"); pad("C1", "-", 32, 13, "GND"); pad("C1", "-ax", 32, 15, "GND")   # wie bei C2
teile += [("D1", "1N5401", "D", (26, 17, 32, 17)), ("C1", "100µ", "C", (31.5, 13), 3.25)]
for ref, c in (("J3", 27), ("J4", 30)): pad(ref, "1", c, 20, "SPK1"); pad(ref, "2", c + 1, 20, "SPK2")
for c, p, n in ((10, "GND", "GND"), (11, "OUT", "PIR"), (12, "5V", "5V")): pad("J2", p, c, 18, n)

LOCH = [(3.8, 3.8), (W - 3.8, 3.8), (3.8, H - 3.8), (W - 3.8, H - 3.8)]     # M3
BREITE = {"VIN": 2.0, "VF": 2.0, "VSTRIP": 2.0, "5V": 1.0, "VDF": 1.2, "TON": .4, "SPK1": 1.2, "SPK2": 1.2}
def breite(n): return BREITE.get(n, .6)
def abstand(n): return .31 if n == "TON" else .45

# --- Autorouter (A*) auf 0,254-mm-Raster; Ebene 0 = unten, 1 = oben
S = .254
nx, ny = int(W / S) + 1, int(H / S) + 1
gx, gy = np.meshgrid(np.arange(nx) * S, np.arange(ny) * S, indexing="ij")
def dist(c):
    x1, y1, x2, y2, r = c
    dx, dy = x2 - x1, y2 - y1; l = dx * dx + dy * dy
    t = np.clip(((gx - x1) * dx + (gy - y1) * dy) / l, 0, 1) if l else 0
    return np.hypot(gx - x1 - t * dx, gy - y1 - t * dy) - r
VIA_D, VIA_BOHR = 1.8, .9
bahnen, vias = [], []                       # (netz, ebene, x1,y1,x2,y2, breite), (netz,x,y)

def sperre(net, w, ebene):
    cl = abstand(net); m = np.minimum(np.minimum(gx, W - gx), np.minimum(gy, H - gy)) < w / 2 + .6
    for x, y in LOCH: m |= dist((x, y, x, y, 3.2)) < w / 2 + .3
    if ebene == 1:                          # keine Signale unter der Antenne
        m |= (gx > X(CL) - 1) & (gx < X(CR + 1) + 1) & (gy < Y(1.2))
    m |= (gx > X(CL) + 1.5) & (gx < X(CR) - 1.5) & (gy < Y(1.2))
    for p in pads:
        if p.net != net: m |= dist(p.cap()) < w / 2 + cl
    for n, e, *c, b in bahnen:
        if n != net and e == ebene: m |= dist((*c, b / 2)) < w / 2 + cl
    for n, x, y in vias:
        if n != net: m |= dist((x, y, x, y, VIA_D / 2)) < w / 2 + cl
    return m

def verlege(net, oben_ok=False):
    w = breite(net); ps = [p for p in pads if p.net == net]
    if len(ps) < 2: return True
    sp = [sperre(net, w, 0), sperre(net, w, 1) if oben_ok else None]
    vs = sperre(net, VIA_D, 0) | sperre(net, VIA_D, 1) if oben_ok else None
    for p in pads if oben_ok else []: vs |= dist(p.cap()) < VIA_D / 2 + .3
    zelle = lambda p: (round(p.x / S), round(p.y / S), 0)
    baum, offen = {zelle(ps[0])}, ps[1:]
    while offen:
        ziele = {zelle(p): p for p in offen}
        best, vor, q = {}, {}, []
        tx = [z[:2] for z in ziele]
        h = lambda i, j: min(max(abs(a - i), abs(b - j)) for a, b in tx)
        for z in baum: best[z, 0] = 0; heapq.heappush(q, (h(*z[:2]), 0, z, 0))
        ende = None
        while q:
            _, g, z, d0 = heapq.heappop(q)
            if g > best.get((z, d0), 1e9): continue
            if z in ziele: ende = (z, d0); break
            i, j, e = z
            for d, (a, b) in enumerate(((1,0),(1,1),(0,1),(-1,1),(-1,0),(-1,-1),(0,-1),(1,-1)), 1):
                u, v = i + a, j + b
                if not (0 <= u < nx and 0 <= v < ny) or sp[e][u, v]: continue
                k = (abs(d - d0)) % 8; k = min(k, 8 - k) if d0 else 0
                if k > 2: continue
                c = g + math.hypot(a, b) * (1.6 if e else 1) + (0, 1.5, 4)[k]
                n = ((u, v, e), d)
                if c < best.get(n, 1e9): best[n] = c; vor[n] = (z, d0); heapq.heappush(q, (c + h(u, v), c, (u, v, e), d))
            if oben_ok and not vs[i, j]:
                n = ((i, j, 1 - e), 0); c = g + 60
                if c < best.get(n, 1e9): best[n] = c; vor[n] = (z, d0); heapq.heappush(q, (c + h(i, j), c, n[0], 0))
        if not ende: return False
        offen.remove(ziele[ende[0]])
        weg = [ende[0]]; n = ende
        while n in vor: n = vor[n]; weg.append(n[0])
        baum |= set(weg); a = weg[0]
        for k in range(1, len(weg)):
            p, c = weg[k - 1], weg[k]
            if p[2] != c[2]: vias.append((net, p[0] * S, p[1] * S)); a = c; continue
            nxt = weg[k + 1] if k + 1 < len(weg) else None
            if nxt and nxt[2] == c[2] and (nxt[0] - c[0], nxt[1] - c[1]) == (c[0] - p[0], c[1] - p[1]): continue
            bahnen.append((net, c[2], a[0] * S, a[1] * S, c[0] * S, c[1] * S, w)); a = c
    return True

def route(folge):
    bahnen.clear(); vias.clear(); fehler = []
    for n in folge:
        if not verlege(n): fehler.append(n)
    return fehler
FOLGE = ["TON","DACL","TONA","3V3","MIC","MICE","D+","D-","VF","VSTRIP","5V","PIR","IO25","DIN","BUSY","IO19","RX","TX","IO17","IO16","VDF","SPK1","SPK2","VIN","CC","IO34"]
if __name__ == "__main__":
    import time; t = time.time(); print("offen:", route(FOLGE), "Vias:", vias, "oben:", sorted({b[0] for b in bahnen if b[1]}), round(time.time() - t), "s")
    import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
    f, ax = plt.subplots(figsize=(16, 10.6)); ax.set_xlim(0, W); ax.set_ylim(H, 0); ax.set_aspect("equal")
    k = 72 * 16 * .775 / W
    for n, e, x1, y1, x2, y2, b in bahnen: ax.plot([x1, x2], [y1, y2], color="crimson" if e else "steelblue", lw=b * k, solid_capstyle="round")
    for p in pads: ax.add_patch(plt.Circle((p.x, p.y), p.d / 2, color="darkorange" if p.net != "GND" else "green")); ax.text(p.x, p.y, str(p.pin), fontsize=6, ha="center", va="center")
    for n, x, y in vias: ax.add_patch(plt.Circle((x, y), .9, color="k"))
    for x, y in LOCH: ax.add_patch(plt.Circle((x, y), 1.6, fill=False))
    import sys; f.savefig(sys.argv[1], dpi=80, bbox_inches="tight")
