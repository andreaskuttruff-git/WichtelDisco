# Erzeugt docs/qr-karten-5x5.html: zwei Karten zu je 5 x 5 cm (WLAN und Handy-Seite)
# und darunter zwei gleich große Rückseiten mit DJ Glitzerzipfel
# Aufruf im Repo-Ordner: python tools/qr-karten-klein.py   (braucht: pip install segno)
# Drucken mit 100 % ("Tatsächliche Größe"), sonst stimmen die 5 cm nicht.
from pathlib import Path
import segno
import segno.helpers

NAME, PASSWORT, SEITE = "WichtelDisko", "snorre2026", "http://192.168.4.1"
docs = Path(__file__).resolve().parent.parent / "docs"

bild = (docs / "dj-glitzerzipfel.svg").read_text(encoding="utf-8")
dj_gross = bild.replace('viewBox="0 0 680 530" width="680" height="530"', 'viewBox="40 15 610 490"')
dj = bild.replace('viewBox="0 0 680 530" width="680" height="530"', 'viewBox="202 62 288 350" class="dj"')


def karte(qr, nr, titel, text):
    code = qr.svg_inline(border=0, dark="#1b1030", omitsize=True)
    return f'''<div class="karte">
 <div class="kopf">{dj}<div><small>Schritt {nr}</small><b>{titel}</b></div></div>
 <div class="qr">{code}</div>
 <div class="text">{text}</div>
</div>'''


rueckseite = f'''<div class="karte rueck">
 <div class="titel">WichtelDisko</div>
 {dj_gross}
 <div class="dreh">Steuere mich mit dem Handy: umdrehen!</div>
</div>'''

wlan = segno.helpers.make_wifi(ssid=NAME, password=PASSWORT, security="WPA")
seite = segno.make(SEITE, error="m", micro=False)
html = f'''<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8"><title>WichtelDisko – QR-Karten 5 x 5 cm</title>
<style>
 @page {{ size: A4; margin: 15mm; }}
 * {{ box-sizing: border-box; }}
 body {{ margin: 0; font-family: "Segoe UI", Arial, sans-serif; color: #1b1030;
        -webkit-print-color-adjust: exact; print-color-adjust: exact; }}
 .blatt {{ display: grid; grid-template-columns: 50mm 50mm; gap: 8mm; }}
 .karte {{ width: 50mm; height: 50mm; border: 0.3mm solid #7b3fe4; background: #fff; overflow: hidden;
          display: flex; flex-direction: column; align-items: center; }}
 .kopf {{ width: 100%; height: 11.5mm; background: #1b1030; color: #fff; display: flex;
         align-items: flex-end; gap: 2mm; padding: 0 2mm; flex: none; }}
 .kopf .dj {{ height: 11mm; width: 9.5mm; flex: none; display: block; }}
 .kopf div {{ align-self: center; line-height: 1.15; }}
 .kopf small {{ display: block; font-size: 6.5pt; color: #ffd75e; }}
 .kopf b {{ font-size: 9pt; }}
 .qr {{ margin: 3.3mm 0 1.4mm; }}
 .qr svg {{ width: 27mm; height: 27mm; display: block; }}
 .text {{ font-size: 6.5pt; line-height: 1.2; text-align: center; }}
 .rueck {{ background: #1b1030; justify-content: space-between; padding: 2.5mm 0 2.6mm; }}
 .rueck svg {{ width: 45mm; height: 36mm; display: block; flex: none; }}
 .titel {{ font-size: 13pt; font-weight: 700; line-height: 1; color: #ffd75e; }}
 .dreh {{ font-size: 6.5pt; line-height: 1; color: #fff; }}
</style></head><body><div class="blatt">
{karte(wlan, 1, "WLAN verbinden", f"{NAME}<br>Passwort: <b>{PASSWORT}</b>")}
{karte(seite, 2, "Disko steuern", f"<b>{SEITE}</b><br>Mobile Daten vorher ausschalten")}
{rueckseite}
{rueckseite}
</div></body></html>'''
(docs / "qr-karten-5x5.html").write_text(html, encoding="utf-8")
print("docs/qr-karten-5x5.html erzeugt")
