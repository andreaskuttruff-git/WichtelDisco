# Erzeugt docs/qr-karte.html (druckbare Karte mit WLAN- und Seiten-QR-Code)
# Aufruf: python tools/qr-karte.py <repo-ordner> <temp-ordner>   (braucht: pip install segno zxing-cpp pillow)
import sys, segno, segno.helpers, zxingcpp
from PIL import Image
repo = sys.argv[1]; tmp = sys.argv[2]
wifi = segno.helpers.make_wifi(ssid="WichtelDisko", password="snorre2026", security="WPA")
url = segno.make("http://192.168.4.1", error="m")
for name, q in (("wifi", wifi), ("url", url)):
    q.save(f"{tmp}/{name}.png", scale=10, border=4)
    r = zxingcpp.read_barcodes(Image.open(f"{tmp}/{name}.png"))
    print(name, "->", [x.text for x in r])
def svg(q):
    return q.svg_inline(scale=1, border=2, dark="#1b1030", light="#ffffff", omitsize=True)
dj = open(f"{repo}/docs/dj-glitzerzipfel.svg", encoding="utf-8").read()
dj = dj.replace(' width="680" height="530"', ' class="dj"')
html = f'''<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8"><title>WichtelDisko – QR-Karte</title>
<style>
 @page {{ size: A6 landscape; margin: 0; }}
 * {{ box-sizing: border-box; }}
 body {{ margin: 0; font-family: "Segoe UI", Arial, sans-serif; color: #1b1030; background: #eee; }}
 .card {{ width: 148mm; height: 105mm; margin: 10mm auto; background: #fff; border: 2.5mm solid #7b3fe4;
         border-radius: 5mm; padding: 4mm 6mm; display: flex; flex-direction: column; }}
 .head {{ display: flex; align-items: center; gap: 4mm; }}
 .dj {{ width: 44mm; height: auto; background: #1b1030; border-radius: 3mm; }}
 h1 {{ margin: 0; font-size: 17pt; color: #c8323c; }}
 .sub {{ margin: 1mm 0 0; font-size: 9.5pt; line-height: 1.35; }}
 .codes {{ display: flex; justify-content: space-around; margin-top: 3mm; flex: 1; }}
 .code {{ text-align: center; width: 60mm; }}
 .code svg {{ width: 40mm; height: 40mm; display: block; margin: 0 auto 1.5mm; }}
 .step {{ font-weight: 600; font-size: 10.5pt; color: #7b3fe4; }}
 .hint {{ font-size: 8.5pt; line-height: 1.3; margin-top: 0.8mm; }}
 .foot {{ text-align: center; font-size: 8pt; color: #666; }}
 @media print {{ body {{ background: #fff; }} .card {{ margin: 0; }} }}
</style></head><body>
<div class="card">
 <div class="head">
  {dj}
  <div>
   <h1>Die Disko hört aufs Handy!</h1>
   <p class="sub">Starten, Lied aussuchen, lauter und leiser drehen und jeden Lichterring
   einzeln schalten – alles vom Handy aus. Euer DJ Glitzerzipfel</p>
  </div>
 </div>
 <div class="codes">
  <div class="code">{svg(wifi)}
   <div class="step">1. Mit der Disko verbinden</div>
   <div class="hint">WLAN „WichtelDisko“<br>Passwort: snorre2026</div></div>
  <div class="code">{svg(url)}
   <div class="step">2. Disko-Seite öffnen</div>
   <div class="hint">http://192.168.4.1<br>vorher mobile Daten ausschalten</div></div>
 </div>
 <div class="foot">Nicht lauter als 100 % – sonst wackeln bei Snorre die Ohren!</div>
</div>
</body></html>'''
open(f"{repo}/docs/qr-karte.html", "w", encoding="utf-8").write(html)
print("ok")
