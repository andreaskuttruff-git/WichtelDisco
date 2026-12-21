// Handy-Seite der WichtelDisko (wird vom ESP32 unter http://192.168.4.1 ausgeliefert)
#pragma once
#include <Arduino.h>

const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>WichtelDisko</title>
<style>
 body{font-family:sans-serif;background:#1b1030;color:#fff;margin:0;padding:16px;text-align:center}
 h1{margin:8px 0 4px;font-size:1.6em}
 #st{margin:0 0 16px;color:#ffd75e;min-height:1.3em}
 button{display:block;width:100%;margin:10px 0;padding:18px;font-size:1.25em;border:0;border-radius:14px;background:#7b3fe4;color:#fff}
 button.big{background:#e43f8f;font-size:1.5em}
 button.grey{background:#555}
 .row{display:flex;gap:10px}.row button{flex:1}
 .tracks{display:grid;grid-template-columns:repeat(5,1fr);gap:8px;margin:10px 0}
 .tracks button{margin:0;padding:14px 0;font-size:1.1em;background:#3a2a5e}
</style></head><body>
<h1>WichtelDisko</h1>
<p id="st">...</p>
<button class="big" onclick="c('next')">Disko! / Nächstes Lied</button>
<button class="grey" onclick="c('stop')">Stopp</button>
<div class="row">
 <button onclick="c('voldown')">Leiser</button>
 <button onclick="c('volup')">Lauter</button>
</div>
<button id="pir" onclick="c('pir')">Bewegungsmelder</button>
<p>Lied wählen</p>
<div class="tracks" id="tr"></div>
<script>
const names=["Warten","Show","Pause"];
function show(s){
 document.getElementById('st').textContent=
  names[s.state]+(s.state==1?' – Lied '+s.track:'')+' · Lautstärke '+s.vol+' %';
 const b=document.getElementById('pir');
 b.textContent='Bewegungsmelder: '+(s.pir?'AN':'AUS');
 b.className=s.pir?'':'grey';
}
function c(cmd,arg){
 fetch('/cmd?c='+cmd+(arg?'&t='+arg:'')).then(r=>r.json()).then(show).catch(()=>{});
}
const tr=document.getElementById('tr');
for(let i=1;i<=%TRACKS%;i++){
 const b=document.createElement('button');b.textContent=i;b.onclick=()=>c('play',i);tr.appendChild(b);
}
c('status');setInterval(()=>c('status'),2000);
</script></body></html>)HTML";
