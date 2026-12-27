"""Strip-Variante: prüft das Layout und erzeugt Gerber/Bohrdaten (ZIP) und die Druckvorlage als PDF.
Aufruf: python erzeugen.py"""
import itertools, sys, zipfile
from pathlib import Path
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from matplotlib.font_manager import FontProperties
from matplotlib.path import Path as MPath
from matplotlib.patches import PathPatch
from matplotlib.textpath import TextPath
from shapely.affinity import affine_transform
from shapely.geometry import LineString, MultiPolygon, Point, Polygon, box
from shapely.ops import unary_union as union
import layout as L
from layout import G, H, LOCH, W, X, Y, pads
hier = Path(__file__).resolve().parent

offen = L.route(L.FOLGE); assert not offen, f"nicht verlegt: {offen}"
def kapsel(x1, y1, x2, y2, r):
    return (Point(x1, y1) if (x1, y1) == (x2, y2) else LineString([(x1, y1), (x2, y2)])).buffer(r, 32)
def teile_von(g): return [p for p in getattr(g, "geoms", [g]) if p.geom_type == "Polygon" and not p.is_empty]
rand = box(0, 0, W, H)

# ---------- Masseflächen ----------
antenne = box(X(L.CL) + 1.3, 0, X(L.CR) - 1.3, Y(1) - 1.5).union(box(X(L.CL) - 1, 0, X(L.CR + 1) + 1, Y(0) - 1.6))
ABST, STEG = .5, .8
gnd = [p for p in pads if p.net == "GND"]
gvias = []
def flaeche(ebene):
    f = rand.buffer(-.8).difference(antenne)
    f = f.difference(union([Point(p).buffer(3.6) for p in LOCH]))
    f = f.difference(union([kapsel(*p.cap()).buffer(ABST) for p in pads]))
    if ebene == 0: f = f.difference(union([kapsel(*b[2:6], b[6] / 2).buffer(ABST) for b in L.bahnen]))
    grund = f.buffer(-.2).buffer(.2)
    stege = []
    for p in gnd:                           # Wärmefallen: vier Stege je Massepin
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            s = kapsel(p.x, p.y, p.x + dx * (p.d / 2 + p.oval / 2 + .9), p.y + dy * (p.d / 2 + .9), STEG / 2)
            fremd = union([kapsel(*q.cap()) for q in pads if q.net != "GND" and abs(q.x-p.x) < 6 and abs(q.y-p.y) < 6] +
                          ([kapsel(*b[2:6], b[6] / 2) for b in L.bahnen] if ebene == 0 else []))
            if (fremd.is_empty or s.distance(fremd) >= .45) and rand.buffer(-.8).contains(s) and not s.intersects(antenne): stege.append(s)
    kupfer = union([grund] + stege + [kapsel(*p.cap()) for p in gnd] + [Point(v).buffer(.9) for v in gvias])
    return [q for q in teile_von(kupfer) if any(q.intersects(Point(p.x, p.y).buffer(.9)) for p in gnd)]
SICHTBAR = ("R", "C")                  # Beine, die man auch oben löten kann
unten, oben = flaeche(0), flaeche(1)
def koerper(art, g, *mass):                # Umriss eines Bauteils von oben
    x1, y1, x2, y2 = X(g[0]), Y(g[1]), X(g[-2]), Y(g[-1]); mx, my = (x1 + x2) / 2, (y1 + y2) / 2
    if art == "C": return Point(mx, my).buffer(mass[0])
    if art == "K": l = (x2 - x1) / 2 + 1.05; return box(mx - l, my - 1.2, mx + l, my + 1.2)
    a, b = {"R": (3.4, 1.2), "D": (4.75, 2.65), "F": (6.0, 1.75)}[art]     # halbe Länge, halbe Breite
    if art == "F": return box(mx - b, my - a, mx + b, my + a)
    return box(mx - a, my - b, mx + a, my + b) if y1 == y2 else box(mx - b, my - a, mx + b, my + a)
teile_koerper = union([koerper(*t[2:]) for t in L.teile] + [kapsel(*p.cap()).buffer(.4) for p in pads])
verdeckt = union([box(X(a) - 1.6, Y(c) - 1.6, X(b) + 1.6, Y(d) + 1.6) for a, b, c, d in   # unter den Buchsenleisten
                  ((L.CL, L.CL, 0, 18), (L.CR, L.CR + 1, 0, 18), (L.PC, L.PC + 7, L.PR, L.PR), (L.PC, L.PC + 7, L.PR + 7, L.PR + 7), (3, 3, 7, 9), (4, 8, 17, 20), (10, 12, 18, 18), (27, 31, 20, 20))])
o_haupt = max(oben, key=lambda p: p.area)
for q in unten:                             # Durchkontaktierungen, wo eine Insel sonst nicht nach oben kommt
    if q is max(unten, key=lambda p: p.area): anzahl = 3
    elif any(p.ref[0] in SICHTBAR and q.contains(Point(p.x, p.y)) for p in gnd): continue
    else: anzahl = 1
    frei = q.buffer(-1.0).intersection(o_haupt.buffer(-1.0)).difference(teile_koerper.buffer(1.0)).difference(verdeckt)
    for _ in range(anzahl):
        if frei.is_empty: break
        g = max(teile_von(frei), key=lambda p: p.area); c = g.representative_point()
        v = (round(c.x, 2), round(c.y, 2)); gvias.append(v); frei = frei.difference(Point(v).buffer(22))
unten, oben = flaeche(0), flaeche(1)

# ---------- Prüfungen ----------
netze = sorted({p.net for p in pads}); fehler = []
kupfer = {0: {}, 1: {}}
for n in netze:
    ps = [kapsel(*p.cap()) for p in pads if p.net == n]
    kupfer[0][n] = union(ps + [kapsel(*b[2:6], b[6] / 2) for b in L.bahnen if b[0] == n]); kupfer[1][n] = union(ps)
kupfer[0]["GND"], kupfer[1]["GND"] = MultiPolygon(unten), MultiPolygon(oben)
kleinster = {}
for e in (0, 1):
    d = [(kupfer[e][a].distance(kupfer[e][b]), a, b) for a, b in itertools.combinations(netze, 2)]
    kleinster[e] = min(d); fehler += [f"Ebene {e}: Abstand {x}" for x in d if x[0] < .3]
for n in netze:
    if n != "GND" and len(teile_von(kupfer[0][n])) != 1: fehler.append(f"Netz {n} unterbrochen")
knoten = [("u", q) for q in unten] + [("o", q) for q in oben]; gr = list(range(len(knoten)))
def f(i):
    while gr[i] != i: i = gr[i]
    return i
for x, y in [(p.x, p.y) for p in gnd if p.ref[0] in SICHTBAR] + gvias:
    t = [i for i, (_, q) in enumerate(knoten) if q.intersects(Point(x, y).buffer(.8))]
    for i in t[1:]: gr[f(i)] = f(t[0])
gnd_teile = {f(next(i for i, (e, q) in enumerate(knoten) if e == "u" and q.intersects(Point(p.x, p.y)))) for p in gnd}
if len(gnd_teile) != 1: fehler.append(f"Masse in {len(gnd_teile)} Teilen")
ab = [(p.x, p.y, p.drill) for p in pads] + [(x, y, .9) for x, y in gvias] + [(x, y, 3.2) for x, y in LOCH]
for a, b in itertools.combinations(ab, 2):
    if ((a[0]-b[0])**2 + (a[1]-b[1])**2) ** .5 - (a[2]+b[2]) / 2 < .5: fehler.append(f"Bohrungen zu nah {a} {b}")
ring = min((p.d - p.drill) / 2 for p in pads)
gleich = [(p.ref, p.pin) for p in gnd if p.ref[0] in SICHTBAR]
print(f"{len(pads)} Pads, {len(netze)} Netze, {len(L.bahnen)} Bahnstücke, Signal-Durchkontaktierungen {len(L.vias)}, Masse-Durchkontaktierungen {gvias}")
print("kleinster Abstand unten", kleinster[0], "oben", kleinster[1], "Restring", ring, "Masseinseln unten", len(unten), "oben", len(oben))
print("FEHLER:" if fehler else "Prüfung: keine Fehler", *fehler, sep="\n")

# ---------- Bestückungsdruck ----------
FP = FontProperties(family="DejaVu Sans", weight="bold")
def text(t, x, y, h, dreh=0, ha="c"):
    out = None
    for r in TextPath((0, 0), str(t), size=10, prop=FP).to_polygons():
        if len(r) > 3: q = Polygon(r).buffer(0); out = q if out is None else out.symmetric_difference(q)
    a, b, c, d = out.bounds; k = h / 7.3; mx = {"c": (a + c) / 2, "l": a, "r": c}[ha]
    g = affine_transform(out, [k, 0, 0, -k, -k * mx, k * 3.65])
    return affine_transform(g, [0, 1, -1, 0, x, y] if dreh else [1, 0, 0, 1, x, y])
def linie(*pts, b=.2): return LineString(pts).buffer(b / 2)
def rahmen(x1, y1, x2, y2, b=.2): return box(x1, y1, x2, y2).exterior.buffer(b / 2)
druck = []
for ref, wert, art, g, *mass in L.teile:
    k = koerper(art, g, *mass); druck.append(k.exterior.buffer(.1))
    x1, y1, x2, y2 = X(g[0]), Y(g[1]), X(g[-2]), Y(g[-1]); mx, my = (x1 + x2) / 2, (y1 + y2) / 2
    a, b, c, d = k.bounds
    if art == "R":
        druck.append(text(f"{ref} {wert}", mx, my, 1.05, 90 if x1 == x2 else 0))
        if x1 == x2: druck += [linie((mx, y1 + 1), (mx, b)), linie((mx, d), (mx, y2 - 1))]
        else: druck += [linie((x1 + 1, my), (a, my)), linie((c, my), (x2 - 1, my))]
    if art == "D":                          # Ring an der Kathode (zweiter Punkt)
        if x1 == x2: druck += [box(a, b + .9, c, b + 1.7) if y2 < y1 else box(a, d - 1.7, c, d - .9), text(f"{ref} {wert}", mx, my + 1.1, .85, 90)]
        else: druck += [box(c - 1.7, b, c - .9, d), text(f"{ref} {wert}", mx - 1.1, my, .85)]
    if art == "K": druck.append(text(ref, (x1 + mx) / 2, my, 1.0) if x2 - x1 > 6 else text(f"{ref} {wert}", a - .4, my, .9, ha="r"))
    if art == "F": druck += [text(ref, mx - 3.2, my - 2, 1.1), text("PTC 1,6 A", mx + 2.9, my, .95, 90), text("optional", mx + 4.4, my, .95, 90)]
    if art == "C":
        p = next(p for p in pads if p.ref == ref and p.pin == "+"); s_ = 1 if p.x > mx else -1
        druck += [text("+", p.x + s_ * .4, my - 2.3, 1.6), text(ref, mx, my - (1.9 if mass[0] < 4 else 2.4), 1.0), text(wert, mx, my + (2 if mass[0] < 4 else 2.6), 1.0)]
xm = (X(L.CL) + X(L.CR)) / 2
druck += [rahmen(X(L.CL) - 1.3, Y(0) - 4.7, X(L.CR) + 1.3, Y(18) + 4.7), text("ESP32", xm, Y(6), 1.8), text("DevKitC V4", xm, Y(7.2), 1.4), text("ANTENNE", xm, Y(0) - 3.2, 1.3), text("USB", xm, Y(18) + 3, 1.5)]
for i, p in enumerate(L.links): druck.append(text(p, X(L.CL) + 1.7, Y(i), .95, ha="l"))
for i, p in enumerate(L.rechts): druck.append(text(p, X(L.CR) - 1.5, Y(i), .95, ha="r"))
x1, y1, x2, y2 = X(L.PC), Y(L.PR), X(L.PC + 7), Y(L.PR + 7)
druck += [rahmen(x1 - 1.3, y1 - 1.4, x2 + 1.3, y2 + 1.4), text("DFPlayer Mini", (x1 + x2) / 2 + 2.6, y1 - 2.6, 1.15), text("SD →", x2 - 1.6, y1 + 6.3, .95)]
for i, (p, _) in enumerate(L.oben): druck.append(text(p, X(L.PC + i), y1 + 3.1, .95, 90))
for i, (p, _) in enumerate(L.unten): druck.append(text(p, X(L.PC + i), y2 - 3.1, .95, 90))
druck += [rahmen(X(3) - 1.3, Y(7) - 1.3, X(3) + 1.3, Y(9) + 1.3), text("J1 Strip", X(3) + 1.6, Y(9) + 2.4, 1.1)]
for i, t in enumerate(("+5V", "DIN", "GND")): druck.append(text(t, X(3) + 1.8, Y(7 + i), 1.0, ha="l"))
druck += [rahmen(X(4) - 1.3, Y(20) - 1.3, X(8) + 1.3, Y(20) + 1.3), text("J5 USB-C-Buchse", X(6), Y(20) + 4.6, 1.1),
          rahmen(X(5) - 1.3, Y(17) - 1.3, X(8) + 1.3, Y(17) + 1.3), text("J6 zum", X(5) + 1.2, Y(17) - 3.5, .95), text("ESP32-USB", X(5) + 1.2, Y(17) - 2.1, .95)]
for i, t in enumerate(("CC", "G", "D+", "D-", "V")):
    druck.append(text(t, X(4 + i), Y(20) + 2.3, 1.1))
    if i: druck.append(text(t, X(4 + i), Y(17) + 2.3, 1.1))
druck += [rahmen(X(10) - 1.3, Y(18) - 1.3, X(12) + 1.3, Y(18) + 1.3), text("J2 PIR", X(9.4), Y(18) - 3.4, 1.1, ha="l")]
for i, t in enumerate(("G", "OUT", "5V")): druck.append(text(t, X(10 + i), Y(18) + 2.1, .85))
druck += [rahmen(X(4) - 1.3, Y(-1) - 1.3, X(6) + 1.3, Y(-1) + 1.3), text("J7 Mikrofon", X(4) - 1.2, Y(-1) - 2.9, .9, ha="l")]
for i, t in enumerate(("3V3", "G", "OUT")): druck.append(text(t, X(4 + i), Y(-1) + 2.0, .8))
for ref, c in (("J3", 27), ("J4", 30)): druck += [rahmen(X(c) - 1.3, Y(20) - 1.3, X(c + 1) + 1.3, Y(20) + 1.3), text("+", X(c), Y(20) - 2, 1.2), text("–", X(c + 1), Y(20) - 2, 1.2), text(f"{ref} LS", X(c + .5), Y(20) + 2.3, 1.1)]
druck += [text("– axial", X(3) + 1.6, Y(4.5), .85, ha="l"), text("– ax", X(32) + 1.3, Y(15) + 1.7, .8)]     # zweites Minus-Lötauge von C2 und C1
druck += [text("WichtelDisko Strip 1.0", X(18.5), H - 2.2, 1.5)]
lochpads = union([kapsel(*p.cap()).buffer(.15) for p in pads] + [Point(p).buffer(2) for p in LOCH] + [Point(v).buffer(1.05) for v in gvias])
druck = union(druck).difference(lochpads).intersection(rand.buffer(-.3))

# ---------- Gerber ----------
def gerber(flaechen, funktion, positiv="Positive"):
    z = ["%TF.GenerationSoftware,WichtelDisko,erzeugen.py*%", f"%TF.FileFunction,{funktion}*%", f"%TF.FilePolarity,{positiv}*%", "%FSLAX46Y46*%", "%MOMM*%", "G01*"]
    c = lambda x, y: f"X{round(x * 1e6)}Y{round((H - y) * 1e6)}"
    def region(ring): pts = list(ring.coords); return ["G36*", c(*pts[0]) + "D02*"] + [c(*p) + "D01*" for p in pts[1:]] + ["G37*"]
    for q in sorted(teile_von(flaechen), key=lambda q: -Polygon(q.exterior).area):
        z += ["%LPD*%"] + region(q.exterior)
        for i in q.interiors: z += ["%LPC*%"] + region(i)
    return "\n".join(z + ["M02*", ""])
cu = {e: union(list(kupfer[e].values()) + [Point(v).buffer(.9) for v in gvias]) for e in (0, 1)}
maske = union([kapsel(*p.cap()).buffer(.08) for p in pads] + [Point(v).buffer(.98) for v in gvias] + [Point(p).buffer(1.7) for p in LOCH])
umriss = "\n".join(["%TF.FileFunction,Profile,NP*%", "%FSLAX46Y46*%", "%MOMM*%", "%ADD10C,0.100000*%", "D10*", "G01*", "X0Y0D02*"] +
                   [f"X{round(x * 1e6)}Y{round(y * 1e6)}D01*" for x, y in ((W, 0), (W, H), (0, H), (0, 0))] + ["M02*", ""])
groessen = sorted({b[2] for b in ab})
def bohrdatei(auswahl, funktion):
    z = ["M48", f"; #@! TF.FileFunction,{funktion}", "METRIC,TZ"] + [f"T{i + 1}C{g:.2f}" for i, g in enumerate(auswahl)] + ["%", "G90", "G05"]
    for i, g in enumerate(auswahl): z += [f"T{i + 1}"] + [f"X{x:.3f}Y{H - y:.3f}" for x, y, d in ab if d == g]
    return "\n".join(z + ["M30", ""])
N = "wichteldisko-strip"
dateien = {f"{N}.GTL": gerber(cu[1], "Copper,L1,Top"), f"{N}.GBL": gerber(cu[0], "Copper,L2,Bot"), f"{N}.GTS": gerber(maske, "Soldermask,Top", "Negative"),
           f"{N}.GBS": gerber(maske, "Soldermask,Bot", "Negative"), f"{N}.GTO": gerber(druck, "Legend,Top"), f"{N}.GKO": umriss, f"{N}-PTH.DRL": bohrdatei([g for g in groessen if g < 3], "Plated,1,2,PTH"),
           f"{N}-NPTH.DRL": bohrdatei([g for g in groessen if g >= 3], "NonPlated,1,2,NPTH")}
with zipfile.ZipFile(hier / "wichteldisko-strip-gerber.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for n, t in dateien.items(): z.writestr(n, t)

# Zweite Fassung für Aisler: eigene Dateinamen, Bohrdaten in Zoll mit 2:4 Stellen
def bohrdatei_zoll(auswahl, funktion):
    z = ["M48", ";FILE_FORMAT=2:4", f"; #@! TF.FileFunction,{funktion}", "INCH,TZ"] + [f"T{i + 1}C{g / 25.4:.4f}" for i, g in enumerate(auswahl)] + ["%", "G90", "G05"]
    for i, g in enumerate(auswahl): z += [f"T{i + 1}"] + [f"X{x / 25.4:.4f}Y{(H - y) / 25.4:.4f}" for x, y, d in ab if d == g]
    return "\n".join(z + ["M30", ""])
aisler = {f"{N}.{neu}.ger": dateien[f"{N}.{alt}"] for alt, neu in (("GTL", "toplayer"), ("GBL", "bottomlayer"), ("GTS", "topsoldermask"),
          ("GBS", "bottomsoldermask"), ("GTO", "topsilkscreen"), ("GKO", "boardoutline"))}
aisler[f"{N}.drills_pth.xln"] = bohrdatei_zoll([g for g in groessen if g < 3], "Plated,1,2,PTH")
aisler[f"{N}.holes_npth.xln"] = bohrdatei_zoll([g for g in groessen if g >= 3], "NonPlated,1,2,NPTH")
with zipfile.ZipFile(hier / "wichteldisko-strip-aisler.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for n, t in aisler.items(): z.writestr(n, t)

# ---------- PDF ----------
def zeichne(ax, geo, farbe, alpha=1.0, z=1):
    for q in teile_von(geo):
        v, c = [], []
        for r in [q.exterior, *q.interiors]:
            pts = list(r.coords); v += pts; c += [MPath.MOVETO] + [MPath.LINETO] * (len(pts) - 2) + [MPath.CLOSEPOLY]
        ax.add_patch(PathPatch(MPath(v, c), fc=farbe, ec="none", alpha=alpha, zorder=z))
def achse(fig, x, y, m, spiegel=False):     # x, y in mm auf A4 quer, m = Maßstab
    ax = fig.add_axes([x / 297, 1 - (y + H * m) / 210, W * m / 297, H * m / 210])
    ax.set_xlim((W, 0) if spiegel else (0, W)); ax.set_ylim(H, 0); ax.axis("off"); return ax
def blatt(): return plt.figure(figsize=(297 / 25.4, 210 / 25.4))
def schreib(fig, x, y, t, **k): fig.text(x / 297, 1 - y / 210, t, va="top", **k)
koerner = union([Point(x, y).buffer(.25) for x, y, _ in ab]); lochkreuz = union([Point(p).buffer(1.6).difference(Point(p).buffer(1.4)) for p in LOCH])
bohrung = union([Point(x, y).buffer(d / 2) for x, y, d in ab])
with PdfPages(hier / "platine-druckvorlage.pdf") as pdf:
    fig = blatt(); schreib(fig, 15, 9, "WichtelDisko Strip-Platine, Entwurf: Bestückungsplan (Ansicht von oben, 2,2-fach vergrößert)", fontsize=13, weight="bold")
    ax = achse(fig, 15, 19, 2.2); zeichne(ax, rand, "#f3f6ef"); zeichne(ax, cu[0], "#9cc3e6", .8, 2)
    zeichne(ax, union([kapsel(*p.cap()) for p in pads] + [Point(v).buffer(.9) for v in gvias]), "#d59a2b", 1, 3); zeichne(ax, bohrung, "white", 1, 4); zeichne(ax, druck, "black", 1, 5); ax.plot([0, W, W, 0, 0], [0, 0, H, H, 0], color="black", lw=1.2)
    schreib(fig, 222, 19, "Stückliste", fontsize=11, weight="bold")
    schreib(fig, 222, 26, "D1, D2: 1N5401\n  (D1 Ring rechts, D2 Ring oben)\nF1: optional, PTC 1,6 A (RXEF160)\n  ohne: Drahtbrücke einlöten,\n  mindestens 0,5 mm²\nR1: 330 Ω\nR2: 5,1 kΩ (weglassen, wenn in\n  der Buchse schon eingebaut)\nR3: 10 kΩ\nR4–R6: 1 kΩ\nR7, R10: 10 kΩ, R8, R9: 100 kΩ\nC3: 1 µF, C4, C5: 100 nF (Keramik\n  oder Folie, keine Polung)\n  R7 und C3 liegen flach unter\n  dem DFPlayer\nC1: 100 µF, + links, höchst. 8 mm\nC2: 1000 µF, + rechts, höchstens\n  10 mm Durchmesser\nC1, C2 axial, stehend: Plus unten,\n  Minus-Draht oben umbiegen, zu\n  „– ax“ / „– axial“\nC3–C5: ein Draht immer ins\n  Einzelloch (C3 links, C4, C5\n  rechts), der andere nach Abstand\nU1: Buchsenleisten 2 × 19\nU2: Buchsenleisten 2 × 8\nJ1: zum Strip, 3-polig\nJ2: Bewegungsmelder, 1 × 3\nJ3, J4: Lautsprecher, 1 × 2\nJ5: 5 Drähte der USB-C-Buchse\nJ6: abgeschnittenes USB-Kabel,\n  Stecker in den ESP32\nJ7: optional, Mikrofon MAX9814\n  (ohne: J7, R10, C5 weglassen)\n4 Bohrungen M3", fontsize=8.5, linespacing=1.36)
    schreib(fig, 15, 166, "Hellblau: Kupfer unten. Oben ist durchgehend Masse.\n"
        "ESP32: Links gibt es eine Pinreihe, rechts zwei zur Wahl: die innere für 22,86 mm Reihenabstand, die äußere für 25,4 mm. Nur eine davon bestücken.\n"
        "Selbst geätzt: Masse-Beine von R2, R9, C4, C5, C1 und C2 (alle –) auch oben löten und durch die " + f"{len(gvias)} freien Masse-Bohrungen ein Stück Draht stecken und beidseitig löten.", fontsize=8.5, linespacing=1.5)
    pdf.savefig(fig); fig.savefig(sys.argv[1] + "/plan.png", dpi=130) if len(sys.argv) > 1 else None
    fig = blatt(); schreib(fig, 15, 9, "Ätzvorlage und Anprobe, Maßstab 1:1 (auf 100 % drucken)", fontsize=13, weight="bold")
    for x, y, geo, t, sp in ((25, 26, cu[0], "UNTERSEITE (Leiterbahnen)", False), (160, 26, cu[1], "OBERSEITE (Masse), gespiegelt", True)):
        ax = achse(fig, x, y, 1, sp); zeichne(ax, geo.difference(koerner), "black"); zeichne(ax, lochkreuz, "black"); ax.plot([0, W, W, 0, 0], [0, 0, H, H, 0], color="black", lw=.4, clip_on=False); schreib(fig, x, y - 6, t, fontsize=9)
    ax = achse(fig, 25, 107, 1); zeichne(ax, druck, "black"); zeichne(ax, bohrung.difference(bohrung.buffer(-.12)), "black"); ax.plot([0, W, W, 0, 0], [0, 0, H, H, 0], color="black", lw=.4, clip_on=False); schreib(fig, 25, 101, "ANPROBE: ausschneiden und Bauteile durchstecken", fontsize=9)
    schreib(fig, 160, 107, "Beide Ätzvorlagen sind für „bedruckte Seite auf das Kupfer“ gezeichnet\n(Tonertransfer oder Belichten mit der Druckseite nach unten).\n\nDeckungsgleich ausrichten: die vier M3-Löcher zuerst bohren.\n\nBohrer: " + ", ".join(f"{g:.1f} mm: {sum(b[2] == g for b in ab)}×" for g in groessen).replace(".", ",") + "\n\nKontrolle: Die Linie ist genau 50 mm lang.", fontsize=9, linespacing=1.5)
    ax = fig.add_axes([160 / 297, 1 - 165 / 210, 50 / 297, 4 / 210]); ax.set_xlim(0, 50); ax.set_ylim(0, 4); ax.axis("off"); ax.plot([0, 50], [2, 2], "k", lw=1); ax.plot([0, 0], [0, 4], "k", lw=1, clip_on=False); ax.plot([50, 50], [0, 4], "k", lw=1, clip_on=False)
    pdf.savefig(fig); fig.savefig(sys.argv[1] + "/film.png", dpi=130) if len(sys.argv) > 1 else None
sys.exit(bool(fehler))
