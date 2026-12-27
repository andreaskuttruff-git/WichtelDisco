"""Prüft das Layout und erzeugt Gerber/Bohrdaten (ZIP) und die Druckvorlage als PDF.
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
            if s.distance(fremd) >= .45 and rand.buffer(-.8).contains(s) and not s.intersects(antenne): stege.append(s)
    kupfer = union([grund] + stege + [kapsel(*p.cap()) for p in gnd] + [Point(v).buffer(.9) for v in gvias])
    return [q for q in teile_von(kupfer) if any(q.intersects(Point(p.x, p.y).buffer(.9)) for p in gnd)]
SICHTBAR = ("R", "Q", "C")                  # Beine, die man auch oben löten kann
unten, oben = flaeche(0), flaeche(1)
teile_koerper = union([box(X(min(g[0], g[2])) + 1, Y(min(g[1], g[3])) - 1.4, X(max(g[0], g[2])) - 1, Y(max(g[1], g[3])) + 1.4)
                       if g[1] == g[3] else box(X(g[0]) - 1.4, Y(min(g[1], g[3])) + 1, X(g[0]) + 1.4, Y(max(g[1], g[3])) - 1)
                       for _, _, a, g in L.teile if a in "RD"] +
                      [Point(X(g[0]), Y(g[1])).buffer(3.4) for _, _, a, g in L.teile if a in "QC"] +
                      [kapsel(*p.cap()).buffer(.4) for p in pads])
verdeckt = union([box(X(a) - 1.6, Y(c) - 1.6, X(b) + 1.6, Y(d) + 1.6) for a, b, c, d in   # unter den Buchsenleisten
                  ((L.CL, L.CL, 0, 18), (L.CR, L.CR + 1, 0, 18), (L.PC, L.PC + 7, L.PR, L.PR), (L.PC, L.PC + 7, L.PR + 7, L.PR + 7), (2, 3, 6, 11))])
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
for ref, wert, art, g in L.teile:
    if art == "R":
        x1, y1, x2, y2 = X(g[0]), Y(g[1]), X(g[2]), Y(g[3]); mx, my = (x1 + x2) / 2, (y1 + y2) / 2
        if y1 == y2: druck += [rahmen(mx - 3.4, my - 1.2, mx + 3.4, my + 1.2), text(f"{ref} {wert}", mx, my, 1.0), linie((x1 + 1, my), (mx - 3.4, my)), linie((mx + 3.4, my), (x2 - 1, my))]
        else: druck += [rahmen(mx - 1.2, my - 3.4, mx + 1.2, my + 3.4), text(f"{ref} {wert}", mx, my, 1.1, 90), linie((mx, y1 + 1), (mx, my - 3.4)), linie((mx, my + 3.4), (mx, y2 - 1))]
    if art == "Q":
        x, y = X(g[0]), Y(g[1]); k = Point(x, y).buffer(2.5).intersection(box(x - 3, y - 1.3, x + 3, y + 3))
        druck += [k.exterior.buffer(.1), text(ref, x + 4.6, y - 1.6, 1.1)]
    if art == "D":
        x1, x2, y = X(g[0]), X(g[2]), Y(g[1]); m = (x1 + x2) / 2
        druck += [rahmen(m - 2.6, y - 1.4, m + 2.6, y + 1.4), box(m + 1.5, y - 1.4, m + 2.1, y + 1.4), text(ref, m - .6, y, 1.1), text(wert, m, y + 2.4, 1.1)]
    if art == "C":
        x, y = X(g[0]), Y(g[1]); druck += [Point(x, y).buffer(3.25).exterior.buffer(.1), text("+", x - 2.6, y - 3, 1.6), text(ref, x + .3, y - 1.9, 1.0), text("100µ", x, y + 2, 1.0)]
xm = (X(L.CL) + X(L.CR)) / 2
druck += [rahmen(X(L.CL) - 1.3, Y(0) - 4.7, X(L.CR) + 1.3, Y(18) + 4.7), text("ESP32", xm, Y(8), 1.8), text("DevKitC V4", xm, Y(9.2), 1.4), text("ANTENNE", xm, Y(0) - 3.2, 1.3), text("USB", xm, Y(18) + 3, 1.5)]
for i, p in enumerate(L.links): druck.append(text(p, X(L.CL) + 1.7, Y(i), .95, ha="l"))
for i, p in enumerate(L.rechts): druck.append(text(p, X(L.CR) - 1.5, Y(i), .95, ha="r"))
x1, y1, x2, y2 = X(L.PC), Y(L.PR), X(L.PC + 7), Y(L.PR + 7)
druck += [rahmen(x1 - 1.3, y1 - 1.4, x2 + 1.3, y2 + 1.4), text("DFPlayer Mini", (x1 + x2) / 2, (y1 + y2) / 2 - 1.2, 1.5), text("SD-Karte →", x2 - 4.2, (y1 + y2) / 2 + 2, 1.2)]
for i, (p, _) in enumerate(L.oben): druck.append(text(p, X(L.PC + i), y1 + 3.1, .95, 90))
for i, (p, _) in enumerate(L.unten): druck.append(text(p, X(L.PC + i), y2 - 3.1, .95, 90))
druck += [rahmen(X(2) - 1.3, Y(6) - 1.3, X(3) + 1.3, Y(11) + 1.3), text("+5V", X(2) - .6, Y(6) - 2.3, 1.1), text("–", X(3), Y(6) - 2.3, 1.1), text("J1 Ketten", X(2.4), Y(11) + 6.4, 1.1)]
KURZ = {1: "R1", 2: "R2", 3: "R3", 4: "R4", 5: "TL", 6: "TR"}
for k, io in enumerate(L.STUFEN):
    n = L.KANAL[io]; druck.append(text(str(n), X(3) + 2.1, Y(6 + k), 1.1)); druck.append(text(f"{n}: {L.NAMEN[n]}", X(5) - 1, Y(3 * k) - 1.95, .95, ha="l"))
druck += [rahmen(X(13) - 1.3, Y(20) - 1.3, X(15) + 1.3, Y(20) + 1.3), text("J2 PIR", X(11.4), Y(20) + 1.2, 1.1, ha="r"), text("5V", X(13) - .3, Y(20) - 2.1, 1.0), text("OUT", X(14), Y(20) - 2.1, 1.0), text("GND", X(15) + .8, Y(20) - 2.1, 1.0)]
for ref, c in (("J3", 32), ("J4", 35)): druck += [rahmen(X(c) - 1.3, Y(20) - 1.3, X(c + 1) + 1.3, Y(20) + 1.3), text("+", X(c), Y(20) - 2, 1.2), text("–", X(c + 1), Y(20) - 2, 1.2), text(f"{ref} LS", X(c + .5), Y(20) + 2.3, 1.1)]
druck += [text("WichtelDisko 1.0", X(24.5), H - 2.2, 1.6)]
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
N = "wichteldisko"
dateien = {f"{N}.GTL": gerber(cu[1], "Copper,L1,Top"), f"{N}.GBL": gerber(cu[0], "Copper,L2,Bot"), f"{N}.GTS": gerber(maske, "Soldermask,Top", "Negative"),
           f"{N}.GBS": gerber(maske, "Soldermask,Bot", "Negative"), f"{N}.GTO": gerber(druck, "Legend,Top"), f"{N}.GKO": umriss, f"{N}-PTH.DRL": bohrdatei([g for g in groessen if g < 3], "Plated,1,2,PTH"),
           f"{N}-NPTH.DRL": bohrdatei([g for g in groessen if g >= 3], "NonPlated,1,2,NPTH")}
with zipfile.ZipFile(hier / "wichteldisko-gerber.zip", "w", zipfile.ZIP_DEFLATED) as z:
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
with zipfile.ZipFile(hier / "wichteldisko-aisler.zip", "w", zipfile.ZIP_DEFLATED) as z:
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
    fig = blatt(); schreib(fig, 15, 9, "WichtelDisko-Platine: Bestückungsplan (Ansicht von oben, 2,2-fach vergrößert)", fontsize=13, weight="bold")
    ax = achse(fig, 15, 19, 2.2); zeichne(ax, rand, "#f3f6ef"); zeichne(ax, cu[0], "#9cc3e6", .8, 2)
    zeichne(ax, union([kapsel(*p.cap()) for p in pads] + [Point(v).buffer(.9) for v in gvias]), "#d59a2b", 1, 3); zeichne(ax, bohrung, "white", 1, 4); zeichne(ax, druck, "black", 1, 5); ax.plot([0, W, W, 0, 0], [0, 0, H, H, 0], color="black", lw=1.2)
    schreib(fig, 240, 19, "Stückliste", fontsize=11, weight="bold")
    schreib(fig, 240, 26, "R1–R6: 47 Ω\nR11–R16: 220 Ω\nR21–R26: 10 kΩ\nR31–R33: 1 kΩ\nQ1–Q6: 2N7000\n  (flache Seite nach oben,\n  zur Antennenkante)\nD1: 1N4007\n  (Ring zu C1)\nC1: 100 µF, + links\nU1: Buchsenleisten 2 × 19\nU2: Buchsenleisten 2 × 8\nJ1: Stiftleiste 2 × 6\nJ2: Stiftleiste 1 × 3\nJ3, J4: Stiftleiste 1 × 2\n4 Bohrungen M3", fontsize=8.5, linespacing=1.45)
    schreib(fig, 15, 166, "Hellblau: Kupfer unten. Oben ist durchgehend Masse.\n"
        "ESP32: Links gibt es eine Pinreihe, rechts zwei zur Wahl: die innere für 22,86 mm Reihenabstand, die äußere für 25,4 mm. Nur eine davon bestücken.\n"
        "Selbst geätzt: Masse-Beine von R21–R26, Q1–Q6 (S) und C1 (–) auch oben löten und durch die " + f"{len(gvias)} freien Masse-Bohrungen ein Stück Draht stecken und beidseitig löten.", fontsize=8.5, linespacing=1.5)
    pdf.savefig(fig); fig.savefig(sys.argv[1] + "/plan.png", dpi=130) if len(sys.argv) > 1 else None
    fig = blatt(); schreib(fig, 15, 9, "Ätzvorlage und Anprobe, Maßstab 1:1 (auf 100 % drucken)", fontsize=13, weight="bold")
    for x, y, geo, t, sp in ((25, 26, cu[0], "UNTERSEITE (Leiterbahnen)", False), (160, 26, cu[1], "OBERSEITE (Masse), gespiegelt", True)):
        ax = achse(fig, x, y, 1, sp); zeichne(ax, geo.difference(koerner), "black"); zeichne(ax, lochkreuz, "black"); ax.plot([0, W, W, 0, 0], [0, 0, H, H, 0], color="black", lw=.4, clip_on=False); schreib(fig, x, y - 6, t, fontsize=9)
    ax = achse(fig, 25, 107, 1); zeichne(ax, druck, "black"); zeichne(ax, bohrung.difference(bohrung.buffer(-.12)), "black"); ax.plot([0, W, W, 0, 0], [0, 0, H, H, 0], color="black", lw=.4, clip_on=False); schreib(fig, 25, 101, "ANPROBE: ausschneiden und Bauteile durchstecken", fontsize=9)
    schreib(fig, 160, 107, "Beide Ätzvorlagen sind für „bedruckte Seite auf das Kupfer“ gezeichnet\n(Tonertransfer oder Belichten mit der Druckseite nach unten).\n\nDeckungsgleich ausrichten: die vier M3-Löcher zuerst bohren.\n\nBohrer: " + ", ".join(f"{g:.1f} mm: {sum(b[2] == g for b in ab)}×" for g in groessen).replace(".", ",") + "\n\nKontrolle: Die Linie ist genau 50 mm lang.", fontsize=9, linespacing=1.5)
    ax = fig.add_axes([160 / 297, 1 - 165 / 210, 50 / 297, 4 / 210]); ax.set_xlim(0, 50); ax.set_ylim(0, 4); ax.axis("off"); ax.plot([0, 50], [2, 2], "k", lw=1); ax.plot([0, 0], [0, 4], "k", lw=1, clip_on=False); ax.plot([50, 50], [0, 4], "k", lw=1, clip_on=False)
    pdf.savefig(fig); fig.savefig(sys.argv[1] + "/film.png", dpi=130) if len(sys.argv) > 1 else None
sys.exit(bool(fehler))
