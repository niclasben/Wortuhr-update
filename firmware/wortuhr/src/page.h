#pragma once
#include <Arduino.h>

static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wortuhr</title>
<link rel="icon" href="data:,">
<style>
:root{color-scheme:light dark;--bg:#f4f5f7;--card:#fff;--text:#1d2530;--muted:#5c6675;--line:#d5dae1;--accent:#2f6299}
@media(prefers-color-scheme:dark){:root{--bg:#14171c;--card:#1e232a;--text:#e8ebef;--muted:#a0a9b5;--line:#39414c;--accent:#7fb0e0}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:16px/1.45 system-ui,sans-serif}
main{max-width:520px;margin:0 auto;padding:20px 16px 90px}
h1{font-size:1.5rem;margin:0}
#sub{color:var(--muted);margin:2px 0 18px}
form,.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:16px;margin-bottom:16px}
h2{font-size:1.05rem;margin:0 0 12px}
label{display:block;margin:12px 0 4px;font-size:.9rem;color:var(--muted)}
label.check{display:flex;gap:10px;align-items:center;font-size:1rem;color:var(--text)}
input,select{font:inherit;color:inherit;background:var(--bg);border:1px solid var(--line);border-radius:8px;padding:9px;width:100%;min-height:44px}
input[type=checkbox]{width:22px;min-height:22px;accent-color:var(--accent);flex:none}
input[type=range]{padding:0;border:0;background:none;accent-color:var(--accent)}
input[type=color]{padding:4px}
.row{display:grid;grid-template-columns:1fr 1fr;gap:12px}
button{font:inherit;font-weight:600;min-height:44px;padding:0 18px;margin-top:16px;border:0;border-radius:8px;background:var(--accent);color:var(--card);cursor:pointer}
button.plain{background:none;color:var(--text);border:1px solid var(--line)}
button:disabled{opacity:.5}
:focus-visible{outline:3px solid var(--accent);outline-offset:2px}
details{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:0 16px;margin-bottom:16px}
summary{font-weight:600;padding:14px 0;cursor:pointer}
details form{border:0;padding:0 0 16px;margin:0}
#others a{color:var(--accent);display:block;padding:6px 0}
.hint{font-size:.88rem;color:var(--muted);margin:8px 0 0}
progress{width:100%;margin-top:12px}
#msg{position:fixed;left:16px;right:16px;bottom:16px;max-width:488px;margin:0 auto;padding:12px 16px;border-radius:10px;background:var(--text);color:var(--bg)}
[hidden]{display:none!important}
</style></head><body><main>
<h1>Wortuhr</h1><p id="sub">Verbinde …</p>
<div class="card" id="safe" hidden><h2>Notbetrieb</h2>
<p class="hint">Die Uhr ist mehrmals kurz nach dem Start ausgefallen. Sie leuchtet deshalb schwächer und ohne Animation. Prüfe das Netzteil oder installiere ein Update.</p>
<button id="leaveSafe" type="button">Normal starten</button></div>

<form data-save><h2>Aussehen</h2>
<div class="row"><div><label for="fg">Schrift</label><input id="fg" type="color"></div>
<div><label for="bg">Hintergrund</label><input id="bg" type="color"></div></div>
<label for="brightness">Helligkeit: <span id="bval"></span></label><input id="brightness" type="range" min="5" max="100" step="5">
<label class="check"><input id="animated" type="checkbox">Animation beim Wechsel der Zeit</label>
<div id="animationRow"><label for="animation">Art der Animation</label><select id="animation" data-type="number"><option value="1">Überblenden</option><option value="2">Buchstabe für Buchstabe</option><option value="3">Buchstabenregen</option><option value="4">Wischen von links</option><option value="5">Aus der Mitte</option><option value="6">Funkeln</option><option value="7">Zufällig wechselnd</option></select>
<p class="hint">Nach dem Speichern zeigt die Uhr die neue Animation einmal vor.</p></div>
<label for="power">Netzteil in mA</label><input id="power" type="number" min="300" max="20000" step="100" inputmode="numeric">
<p class="hint">Steht auf dem Netzteil (2 A = 2000 mA). Die Uhr dimmt automatisch, bevor es überlastet wird.</p>
<button>Speichern</button></form>

<form data-save><h2>Zeit</h2>
<label for="minuteMode">Minuten</label><select id="minuteMode" data-type="number"><option value="0">Runden (:53–:57 = fünf vor)</option><option value="1">Abrunden (:55–:59 = fünf vor)</option></select>
<div id="wording"><label for="threeQuarter">Viertelstunden</label><select id="threeQuarter" data-type="bool"><option value="0">viertel nach / viertel vor</option><option value="1">viertel / dreiviertel</option></select></div>
<label class="check"><input id="tzAuto" type="checkbox">Mitteleuropa, Sommerzeit automatisch</label>
<div id="tzRow"><label for="tz">Feste Zeitzone (ohne Sommerzeit)</label><select id="tz" data-type="number"></select></div>
<label for="ntp">Zeitserver</label><input id="ntp" maxlength="64" autocapitalize="none" spellcheck="false">
<button>Speichern</button></form>

<form data-save><h2>Nachtmodus</h2>
<label class="check"><input id="night" type="checkbox">Nachts dimmen oder ausschalten</label>
<div class="row"><div><label for="nightStart">Von</label><input id="nightStart" type="time" required></div>
<div><label for="nightEnd">Bis</label><input id="nightEnd" type="time" required></div></div>
<label for="nightBrightness">Helligkeit nachts: <span id="nval"></span></label><input id="nightBrightness" type="range" min="0" max="50" step="1">
<button>Speichern</button></form>

<form id="nameForm"><h2>Adresse</h2>
<label for="name">Name der Uhr</label><input id="name" maxlength="24" required autocapitalize="none" spellcheck="false">
<p class="hint">Erreichbar unter <b id="url"></b>. Ist der Name schon vergeben, hängt die Uhr eine eigene Kennung an.</p>
<button>Speichern und neu starten</button>
<button class="plain" id="find" type="button">Weitere Uhren suchen</button><div id="others"></div></form>

)HTML" SPECIAL_HTML R"HTML(<details><summary>Aufbau der Uhr</summary><form data-save data-confirm="Nur ändern, wenn falsche Buchstaben leuchten. Wirklich übernehmen?">
<p class="hint"><b>Normalerweise nichts ändern.</b> Diese Werte müssen zur Frontplatte und zum Einbau der LEDs passen. Sie bleiben auch nach Updates erhalten.</p>
<label for="language">Sprache der Frontplatte</label><select id="language"></select>
<label for="rotation">LED-Platte gedreht um (im Uhrzeigersinn, von vorne)</label><select id="rotation" data-type="number"><option value="0">0° (erste LED unten links)</option><option value="1">90° (oben links, Streifen senkrecht)</option><option value="2">180° (oben rechts)</option><option value="3">270° (unten rechts, Streifen senkrecht)</option></select>
<label class="check"><input id="mirrored" type="checkbox">Links und rechts vertauscht</label>
<label class="check"><input id="ledCheck" type="checkbox">LED-Test beim Einschalten</label>
<button>Übernehmen</button></form></details>

<form id="upd"><h2>Firmware-Update</h2>
<p class="hint">Installiert: <span id="ver"></span></p>
<div id="onlineRow"><button id="online" type="button">Nach Update suchen</button>
<p class="hint">Dein Gerät lädt die neue Version aus dem Internet und schickt sie an die Uhr.</p></div>
<label for="file">Oder Firmware-Datei (.bin) auswählen</label><input id="file" type="file" accept=".bin" required>
<progress id="prog" max="1" value="0" hidden></progress>
<p class="hint">Uhr währenddessen nicht vom Strom trennen.</p>
<button class="plain">Datei installieren</button></form>

<div class="card"><h2>Zustand</h2><p class="hint" id="state"></p></div>

<div class="card"><h2>WLAN</h2><p class="hint" id="wifi"></p>
<button class="plain" id="forget" type="button">WLAN neu einrichten</button></div>
</main><div id="msg" role="status" hidden></div>
<script>
var $=function(i){return document.getElementById(i)},cfg={},timer;
function msg(t,stay){$('msg').textContent=t;$('msg').hidden=false;clearTimeout(timer);if(!stay)timer=setTimeout(function(){$('msg').hidden=true},4000)}
function hm(m){return('0'+Math.floor(m/60)).slice(-2)+':'+('0'+m%60).slice(-2)}
function mins(t){var p=t.split(':');return p[0]*60+ +p[1]}
function view(){$('bval').textContent=$('brightness').value+' %';$('nval').textContent=+$('nightBrightness').value?$('nightBrightness').value+' %':'aus';$('tzRow').hidden=$('tzAuto').checked;$('animationRow').hidden=!$('animated').checked}
for(var i=-12;i<=14;i++)$('tz').add(new Option('UTC'+(i<0?i:'+'+i),i*3600));
function send(method,path,body){return fetch(path,{method:method,headers:{'Content-Type':'application/json'},body:JSON.stringify(body)}).then(function(r){return r.ok?r.json():r.text().then(function(t){throw Error(t)})})}
function read(e){if(e.type=='checkbox')return e.checked;if(e.type=='time')return mins(e.value);
if(e.type=='number'||e.type=='range'||e.dataset.type=='number')return +e.value;return e.dataset.type=='bool'?e.value=='1':e.value}
function write(e,v){if(e.type=='checkbox')e.checked=v;else if(e.type=='time')e.value=hm(v);else e.value=e.dataset.type=='bool'?+v:v}
function since(s){var d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return d?d+' T '+h+' Std':h?h+' Std '+m+' Min':m+' Min'}
function kb(b){return(b/1024).toFixed(1).replace('.',',')+' KB'}
function load(){return fetch('/api/config').then(function(r){return r.json()}).then(function(c){cfg=c;
$('language').textContent='';c.languages.forEach(function(l){$('language').add(new Option(l.name,l.id))});
document.querySelectorAll('form[data-save] [id],#name').forEach(function(e){if(e.id in c)write(e,c[e.id])});
$('wording').hidden=!c.hasThreeQuarter;$('url').textContent='http://'+c.host+'.local';
$('sub').textContent=c.host+(c.now==null?', wartet auf die Uhrzeit':', '+hm(c.now)+' Uhr');
$('ver').textContent=c.version;$('safe').hidden=!c.safeMode;$('onlineRow').hidden=!c.updateUrl;$('state').textContent='Letzter Start: '+c.lastStart+'. Läuft seit '+since(c.uptime)+'. Abstürze seit dem Einschalten: '+c.crashes+'. Freier Speicher: '+kb(c.heap)+', niedrigster Wert '+kb(c.lowestHeap)+'.';$('wifi').textContent='IP-Adresse '+c.ip+', Signal '+c.rssi+' dBm';view()})}
$('brightness').oninput=$('nightBrightness').oninput=$('tzAuto').onchange=$('animated').onchange=view;
document.querySelectorAll('form[data-save]').forEach(function(f){f.onsubmit=function(e){e.preventDefault();if(f.dataset.confirm&&!confirm(f.dataset.confirm))return;
var b=f.querySelector('button:not([type])'),d={};f.querySelectorAll('input,select').forEach(function(x){d[x.id]=read(x)});b.disabled=true;
send('PUT','/api/config',d).then(function(){msg('Gespeichert');if(d.language&&d.language!=cfg.language)return load()}).catch(function(e){msg('Nicht gespeichert: '+e.message)}).then(function(){b.disabled=false})}});
$('nameForm').onsubmit=function(e){e.preventDefault();send('PUT','/api/name',{name:$('name').value}).then(function(r){$('name').value=r.name;$('url').textContent='http://'+r.name+'.local';
msg('Gespeichert. Die Uhr startet neu und ist dann unter http://'+r.name+'.local erreichbar.',1)}).catch(function(e){msg('Nicht gespeichert: '+e.message)})};
$('find').onclick=function(){var b=this,o=$('others');b.disabled=true;o.textContent='Suche …';fetch('/api/clocks').then(function(r){return r.json()}).then(function(l){
o.textContent=l.length?'':'Keine weitere Uhr gefunden.';l.forEach(function(c){var a=document.createElement('a');a.href='http://'+c.ip+'/';a.textContent=c.name+' ('+c.ip+')';o.appendChild(a)})}).catch(function(){o.textContent='Suche fehlgeschlagen.'}).then(function(){b.disabled=false})};
function newer(a,b){a=a.split('.');b=b.split('.');for(var i=0;i<Math.max(a.length,b.length);i++){var d=(+a[i]||0)-(+b[i]||0);if(d)return d>0}return false}
function busy(on){$('upd').querySelectorAll('button').forEach(function(b){b.disabled=on})}
function install(buf){var s=new TextDecoder('latin1').decode(buf),m=s.match(new RegExp('WORTUHR-'+'FIRMWARE:([a-z0-9-]+):([0-9.]+);'));
if(!m||m[1]!=cfg.hardware)return msg('Das ist keine passende Firmware für diese Uhr.');
if(!confirm('Version '+m[2]+' installieren?'))return;busy(true);$('prog').hidden=false;
var x=new XMLHttpRequest(),d=new FormData();d.append('firmware',new Blob([buf]),'wortuhr.bin');x.open('POST','/update');x.setRequestHeader('X-Wortuhr',m[1]);x.setRequestHeader('X-Size',buf.byteLength);
x.upload.onprogress=function(p){$('prog').value=p.loaded/p.total};
x.onload=function(){if(x.status==200){msg('Update installiert. Die Uhr startet neu …',1);setTimeout(function(){location.reload()},25000)}else{busy(false);msg('Update fehlgeschlagen: '+x.responseText)}};
x.onerror=function(){busy(false);msg('Verbindung unterbrochen. Die bisherige Firmware bleibt aktiv.')};x.send(d)}
function get(u){return fetch(u,{cache:'no-store'}).then(function(r){if(!r.ok)throw Error();return r})}
$('upd').onsubmit=function(e){e.preventDefault();var f=$('file').files[0],rd=new FileReader();if(!f)return;rd.onload=function(){install(rd.result)};rd.readAsArrayBuffer(f)};
$('online').onclick=function(){busy(true);msg('Suche nach Updates …',1);get(cfg.updateUrl+'manifest.json').then(function(r){return r.json()}).then(function(m){
if(!newer(m.version,cfg.version)){busy(false);return msg('Die Uhr ist auf dem neuesten Stand.')}
return get(new URL(m.builds[0].parts[0].path,cfg.updateUrl)).then(function(r){return r.arrayBuffer()}).then(function(b){busy(false);$('msg').hidden=true;install(b)})}).catch(function(){busy(false);msg('Update nicht erreichbar. Hat dein Gerät Internet?')})};
$('leaveSafe').onclick=function(){fetch('/api/safe-mode',{method:'DELETE'}).then(function(){msg('Die Uhr startet neu …',1);setTimeout(function(){location.reload()},20000)})};
$('forget').onclick=function(){if(confirm('WLAN-Zugang löschen? Danach musst du die Uhr über ihr eigenes WLAN „'+cfg.setupWifi+'“ neu einrichten.'))fetch('/api/wifi',{method:'DELETE'}).then(function(){msg('Verbinde dich jetzt mit dem WLAN „'+cfg.setupWifi+'“.',1)})};
load().catch(function(){msg('Die Uhr antwortet nicht. Bitte Seite neu laden.',1)});
</script></body></html>)HTML";
