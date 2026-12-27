// Handy-Seite der Strip-Variante (wird vom ESP32 unter http://192.168.4.1 ausgeliefert)
#pragma once
#include <Arduino.h>

const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>WichtelDisko Strip</title>
<style>
 body{font-family:sans-serif;background:#1b1030;color:#fff;margin:0;padding:16px;text-align:center}
 #st{margin:0 0 16px;color:#ffd75e;min-height:1.3em}
 button{display:block;width:100%;margin:10px 0;padding:18px;font-size:1.25em;border:0;border-radius:14px;background:#7b3fe4;color:#fff}
 button.big{background:#e43f8f;font-size:1.5em}
 button.grey{background:#555}
 .row{display:flex;gap:10px}.row button{flex:1}
 .tracks{display:grid;grid-template-columns:repeat(5,1fr);gap:8px;margin:10px 0}
 .tracks button{margin:0;padding:14px 0;font-size:1.1em;background:#3a2a5e}
 .lights{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin:10px 0}
 .lights button{margin:0;padding:14px 0;font-size:1.05em;background:#3a2a5e}
 .lights button.on{background:#ffd75e;color:#1b1030}
 input[type=color]{width:100%;height:56px;border:0;border-radius:14px;background:#3a2a5e;padding:6px;box-sizing:border-box}
 .row.small button{padding:12px 0;font-size:1em}
 h2{font-size:1.1em;font-weight:normal;margin:22px 0 4px;color:#ffd75e}
</style></head><body>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 680 530" style="width:100%;max-width:340px;display:block;margin:0 auto" role="img"><title>DJ Glitzerzipfel</title>
<line x1="120" y1="20" x2="120" y2="76" stroke="#8a96a8" stroke-width="1.5"/>
<circle cx="120" cy="110" r="34" fill="#cfd6e0" stroke="#8a96a8" stroke-width="1"/>
<ellipse cx="120" cy="110" rx="34" ry="11" fill="none" stroke="#8a96a8" stroke-width="1"/>
<ellipse cx="120" cy="110" rx="34" ry="23" fill="none" stroke="#8a96a8" stroke-width="1"/>
<ellipse cx="120" cy="110" rx="11" ry="34" fill="none" stroke="#8a96a8" stroke-width="1"/>
<ellipse cx="120" cy="110" rx="23" ry="34" fill="none" stroke="#8a96a8" stroke-width="1"/>
<circle cx="108" cy="98" r="5" fill="#ffffff"/>
<line x1="150" y1="130" x2="200" y2="160" stroke="#ffd75e" stroke-width="2" stroke-dasharray="4 5"/>
<line x1="140" y1="142" x2="165" y2="200" stroke="#ffd75e" stroke-width="2" stroke-dasharray="4 5"/>
<line x1="90" y1="135" x2="60" y2="190" stroke="#ffd75e" stroke-width="2" stroke-dasharray="4 5"/>
<path d="M470,134 L474,146 L486,150 L474,154 L470,166 L466,154 L454,150 L466,146 Z" fill="#f2b705"/>
<path d="M215,168 L218,177 L227,180 L218,183 L215,192 L212,183 L203,180 L212,177 Z" fill="#f2b705"/>
<path d="M540,240 L542.5,247.5 L550,250 L542.5,252.5 L540,260 L537.5,252.5 L530,250 L537.5,247.5 Z" fill="#f2b705"/>
<path d="M170,290 L172.5,297.5 L180,300 L172.5,302.5 L170,310 L167.5,302.5 L160,300 L167.5,297.5 Z" fill="#f2b705"/>
<path d="M500,60 L502,66 L508,68 L502,70 L500,76 L498,70 L492,68 L498,66 Z" fill="#f2b705"/>
<ellipse cx="556" cy="162" rx="9" ry="6.5" fill="#7b3fe4"/>
<line x1="564" y1="161" x2="564" y2="126" stroke="#7b3fe4" stroke-width="3"/>
<path d="M564,126 Q574,130 576,142" fill="none" stroke="#7b3fe4" stroke-width="3"/>
<ellipse cx="600" cy="212" rx="9" ry="6.5" fill="#e43f8f"/>
<ellipse cx="626" cy="204" rx="9" ry="6.5" fill="#e43f8f"/>
<line x1="608" y1="211" x2="608" y2="178" stroke="#e43f8f" stroke-width="3"/>
<line x1="634" y1="203" x2="634" y2="170" stroke="#e43f8f" stroke-width="3"/>
<line x1="608" y1="178" x2="634" y2="170" stroke="#e43f8f" stroke-width="5"/>
<path d="M232,425 Q245,352 300,345 L380,345 Q435,352 448,425 Z" fill="#2e7d4f"/>
<path d="M255,365 Q248,380 268,392" fill="none" stroke="#2e7d4f" stroke-width="18" stroke-linecap="round"/>
<path d="M425,365 Q432,380 412,392" fill="none" stroke="#2e7d4f" stroke-width="18" stroke-linecap="round"/>
<path d="M248,318 Q250,420 340,482 Q430,420 432,318 Q340,345 248,318 Z" fill="#f4f1ea" stroke="#d9d3c7" stroke-width="1"/>
<path d="M290,360 Q300,400 330,430" fill="none" stroke="#d9d3c7" stroke-width="1.5"/>
<path d="M390,360 Q380,400 350,430" fill="none" stroke="#d9d3c7" stroke-width="1.5"/>
<path d="M250,302 C280,210 320,115 385,82 C405,72 428,80 430,100 C405,100 385,125 375,165 C365,220 405,268 430,302 Z" fill="#c8323c"/>
<circle cx="432" cy="104" r="14" fill="#f2b705"/>
<circle cx="300" cy="255" r="2.5" fill="#ffd75e"/>
<circle cx="330" cy="205" r="2.5" fill="#ffd75e"/>
<circle cx="360" cy="150" r="2.5" fill="#ffd75e"/>
<circle cx="345" cy="265" r="2.5" fill="#ffd75e"/>
<circle cx="385" cy="235" r="2.5" fill="#ffd75e"/>
<circle cx="312" cy="285" r="2.5" fill="#ffd75e"/>
<circle cx="370" cy="200" r="2" fill="#ffffff"/>
<circle cx="320" cy="235" r="2" fill="#ffffff"/>
<circle cx="395" cy="110" r="2" fill="#ffffff"/>
<path d="M245,298 Q340,325 435,298 L438,320 Q340,347 242,320 Z" fill="#f4f1ea" stroke="#d9d3c7" stroke-width="1"/>
<ellipse cx="340" cy="343" rx="27" ry="21" fill="#f2b48c"/>
<ellipse cx="331" cy="336" rx="7" ry="5" fill="#f8cfb0"/>
<path d="M241,298 Q340,168 439,298" fill="none" stroke="#2b2b33" stroke-width="8" stroke-linecap="round"/>
<rect x="226" y="292" width="28" height="50" rx="11" fill="#2b2b33"/>
<rect x="426" y="292" width="28" height="50" rx="11" fill="#2b2b33"/>
<circle cx="240" cy="317" r="6" fill="#e43f8f"/>
<circle cx="440" cy="317" r="6" fill="#e43f8f"/>
<rect x="150" y="405" width="380" height="95" rx="6" fill="#3a2a5e"/>
<rect x="150" y="393" width="380" height="16" rx="4" fill="#4b3878"/>
<ellipse cx="245" cy="396" rx="62" ry="13" fill="#1a1a1a"/>
<ellipse cx="245" cy="396" rx="40" ry="8" fill="none" stroke="#333333" stroke-width="1"/>
<ellipse cx="245" cy="396" rx="14" ry="4" fill="#e43f8f"/>
<ellipse cx="435" cy="396" rx="62" ry="13" fill="#1a1a1a"/>
<ellipse cx="435" cy="396" rx="40" ry="8" fill="none" stroke="#333333" stroke-width="1"/>
<ellipse cx="435" cy="396" rx="14" ry="4" fill="#7b3fe4"/>
<circle cx="272" cy="392" r="11" fill="#f2b48c"/>
<circle cx="408" cy="392" r="11" fill="#f2b48c"/>
<rect x="326" y="398" width="6" height="10" rx="2" fill="#ffd75e"/>
<rect x="340" y="396" width="6" height="12" rx="2" fill="#ffd75e"/>
<rect x="354" y="399" width="6" height="9" rx="2" fill="#ffd75e"/>
<text x="340" y="464" text-anchor="middle" font-family="sans-serif" font-size="22" font-weight="bold" fill="#ffd75e">DJ Glitzerzipfel</text>
<circle cx="190" cy="480" r="4" fill="#e43f8f"/>
<circle cx="210" cy="480" r="4" fill="#f2b705"/>
<circle cx="470" cy="480" r="4" fill="#2e9e6a"/>
<circle cx="490" cy="480" r="4" fill="#7b3fe4"/>
</svg>
<p id="st">...</p>
<button class="big" id="di" onclick="c('next')">Disko! / Nächstes Lied</button>
<button class="grey" onclick="c('stop')">Stopp</button>
<div class="row">
 <button onclick="c('voldown')">Leiser</button>
 <button onclick="c('volup')">Lauter</button>
</div>
<button id="pir" onclick="c('pir')">Bewegungsmelder</button>
<button id="au" onclick="c('aussen')">Musik von außen</button>
<h2>Licht</h2>
<p id="lm" style="margin:0;color:#bbb">Automatik</p>
<div class="row small">
 <button onclick="c('dunkler')">Dunkler</button>
 <button onclick="c('heller')">Heller</button>
</div>
<button id="vo" onclick="c('voll')">Netzteil</button>
<div class="lights" id="li"></div>
<input type="color" id="fa" value="#ff8000" aria-label="Farbe wählen">
<div class="row small">
 <button onclick="farbe()">Diese Farbe</button>
 <button onclick="c('farbe','000000')">Licht aus</button>
 <button class="grey" onclick="c('auto')">Automatik</button>
</div>
<h2>Lied wählen</h2>
<div class="tracks" id="tr"></div>
<script>
const names=["Warten","Show","Pause"];
function show(s){
 document.getElementById('st').textContent=
  (s.aussen?['Warten auf Musik von außen','Lichtshow zu Musik von außen','Pause'][s.state]:
   names[s.state]+(s.state==1?' – Lied '+s.track:''))+' · Lautstärke '+s.vol+' %';
 const b=document.getElementById('pir');
 b.textContent='Bewegungsmelder: '+(s.pir?'AN':'AUS');
 b.className=s.pir?'':'grey';
 const a=document.getElementById('au');a.className=s.aussen?'':'grey';
 document.getElementById('di').textContent=!s.aussen?'Disko! / Nächstes Lied':s.state==1?'Nächster Effekt':'Licht jetzt starten';
 a.textContent='Musik von außen (Mikrofon): '+(s.aussen?'AN':'AUS');
 document.getElementById('lm').textContent='Helligkeit '+s.hell+' % · '+
  (s.licht==0?'Automatik':s.licht==1?fxn[s.fx]:s.farbe=='000000'?'aus':'feste Farbe')+
  (s.state!=1||s.licht==2?'':s.tempo<0?' · fester Takt':s.tempo?' · Takt '+s.tempo:' · nach Bass');
 const v=document.getElementById('vo');v.disabled=s.stark;v.className=s.stark||s.voll?'':'grey';
 v.textContent=s.stark?'Netzteil 3 A erkannt: volles Licht':s.voll?'Mehr Licht freigegeben (Netzteil ab 2 A)':'Licht gedrosselt (PC?) – freigeben';
 lb.forEach((x,i)=>x.className=(s.licht==1&&s.fx==i)?'on':'');
}
function c(cmd,arg){
 fetch('/cmd?c='+cmd+(arg?'&t='+arg:'')).then(r=>r.json()).then(show).catch(()=>{});
}
function farbe(){c('farbe',document.getElementById('fa').value.slice(1));}
// Reihenfolge wie EFFEKTE[] in effekte.h
const fxn=['Regenbogen','Kometen','Puls','Wechsel','Welle','Funkeln','Bass'];
const li=document.getElementById('li');
const lb=fxn.map((n,i)=>{const b=document.createElement('button');b.textContent=n;
 b.onclick=()=>c('fx',String(i));li.appendChild(b);return b;});
const tr=document.getElementById('tr');
for(let i=1;i<=%TRACKS%;i++){
 const b=document.createElement('button');b.textContent=i;b.onclick=()=>c('play',i);tr.appendChild(b);
}
c('status');setInterval(()=>c('status'),2000);
</script></body></html>)HTML";
