/*
  STC-1000 LED mapper with REAL GPIO pair drive.
  ESP32-C3 SuperMini, Arduino-ESP32 core 3.x.
  Six scanned display lines: GPIO {6, 7, 0, 1, 20, 21}; GPIO10 (CH5) is held LOW.
  All 15 four-line groups are tested with all 14 mixed HIGH/LOW patterns, excluding all-LOW and all-HIGH. The other two scan lines remain Hi-Z.
  GPIO10 (CH5) stays OUTPUT LOW. Static drive remains active until the next step or STOP.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "p.c"
// static const char* WIFI_SSID = "YOUR_WIFI_SSID";
// static const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
static const char* AP_SSID = "STC1000-LED-Mapper";
static const char* AP_PASSWORD = "stc1000test";
static constexpr uint32_t WIFI_TIMEOUT_MS = 12000;
static constexpr uint8_t LINE_COUNT = 6;
static constexpr uint8_t ENABLE_PIN = 10; // CH5: held LOW, excluded from pair scan
static const uint8_t DISPLAY_PINS[LINE_COUNT] = {6, 7, 0, 1, 20, 21};
WebServer server(80);
static int activeStep = -1;
static bool driveRunning = false;

static void allLinesHiZ() {
  // CH5 / GPIO10 is held LOW throughout the test; it is not part of the pair scan.
  digitalWrite(ENABLE_PIN, LOW);
  pinMode(ENABLE_PIN, OUTPUT);
  for (uint8_t i = 0; i < LINE_COUNT; ++i) {
    pinMode(DISPLAY_PINS[i], INPUT);
    digitalWrite(DISPLAY_PINS[i], LOW); // INPUT + LOW latch: internal pull-up disabled
  }
}
static bool quadForStep(int step, uint8_t selected[4], uint8_t &highMask) {
  if (step < 0 || step >= 210) return false;
  const uint8_t groupIndex = step / 14;
  highMask = (step % 14) + 1;
  uint8_t index = 0;
  for (uint8_t i = 0; i < 3; ++i) {
    for (uint8_t j = i + 1; j < 4; ++j) {
      for (uint8_t k = j + 1; k < 5; ++k) {
        for (uint8_t l = k + 1; l < 6; ++l) {
          if (index++ == groupIndex) {
            selected[0] = i; selected[1] = j; selected[2] = k; selected[3] = l;
            return true;
          }
        }
      }
    }
  }
  return false;
}
static void applyQuad() {
  uint8_t selected[4], highMask;
  allLinesHiZ();
  if (!driveRunning || !quadForStep(activeStep, selected, highMask)) return;
  for (uint8_t p = 0; p < 4; ++p) {
    digitalWrite(DISPLAY_PINS[selected[p]], (highMask & (1u << p)) ? HIGH : LOW);
    pinMode(DISPLAY_PINS[selected[p]], OUTPUT);
  }
}
static void selectDriveStep(int step) {
  uint8_t selected[4], highMask;
  allLinesHiZ();
  if (!quadForStep(step, selected, highMask)) {
    driveRunning = false;
    activeStep = -1;
    return;
  }
  activeStep = step;
  driveRunning = true;
  applyQuad();
}

const char webpage[] PROGMEM = R"rawliteral(
<!doctype html><html lang="hu"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#111827"><title>STC-1000 LED mapper</title>
<style>
:root{color-scheme:dark;--bg:#111827;--panel:#1f2937;--muted:#9ca3af;--red:#ff3b30;--off:#4b2024;--line:#374151}
*{box-sizing:border-box}body{margin:0;padding:20px;font:16px/1.45 system-ui,sans-serif;background:var(--bg);color:#f9fafb}
main{max-width:900px;margin:auto}h1{font-size:clamp(1.35rem,4vw,2rem);margin:0 0 5px}.sub,.status{color:var(--muted)}
.panel{background:var(--panel);border:1px solid var(--line);border-radius:16px;padding:16px;margin:14px 0}
.display-wrap{background:#090d14;border:1px solid #374151;border-radius:14px;padding:clamp(10px,3vw,24px);overflow:hidden}
svg{display:block;width:100%;height:auto;max-height:340px;user-select:none;touch-action:manipulation}
.segment{fill:var(--off);stroke:#7f1d1d;stroke-width:1.5;cursor:pointer;transition:fill .12s}
.segment.selected{fill:var(--red);filter:drop-shadow(0 0 5px #ff453a)}
.segment:focus{outline:none;stroke:#fff;stroke-width:3}
.indicator-text{fill:#fca5a5;font-size:19px;font-weight:700;cursor:pointer}
.indicator-text.selected{fill:#fff;text-shadow:0 0 8px #ff453a}
.digit-label{fill:#9ca3af;font-size:12px;text-anchor:middle}
.controls{display:flex;flex-wrap:wrap;gap:9px;margin-top:14px}
button{border:0;border-radius:10px;padding:12px 16px;font-size:15px;font-weight:650;color:white;background:#374151;cursor:pointer}
button.primary{background:#2563eb}button.good{background:#15803d}button.warn{background:#9a3412}
button:disabled{opacity:.4;cursor:not-allowed}.step{font-size:1.1rem;font-weight:700}
.legend{display:flex;gap:14px;flex-wrap:wrap;color:var(--muted);font-size:13px;margin-top:10px}
.dot{display:inline-block;width:10px;height:10px;border-radius:3px;background:var(--off);margin-right:5px}
.dot.active{background:var(--red)}.pill{display:inline-block;padding:4px 9px;border-radius:99px;background:#3f1d20;color:#fecaca;font-size:12px;font-weight:700}
.saved-list{display:flex;flex-wrap:wrap;gap:6px;margin-top:10px}.saved{font-size:12px;padding:4px 7px;border-radius:6px;background:#374151;color:#d1d5db}
.note{font-size:13px;color:#fbbf24}@media(max-width:520px){body{padding:12px}.panel{padding:12px}.controls button{flex:1 1 42%}}
</style></head><body><main>
<h1>STC-1000 LED azonosító</h1><p class="sub">Kattints azokra az elemekre, amelyek a fizikai kijelzőn világítanak.</p>
<section class="panel">
<div class="step" id="stepTitle">Tesztlépés 1 / 210</div>
<p class="status" id="driveInfo">Mind a 15 négy-GPIO csoport 14 vegyes HIGH/LOW mintája sorra kerül; a másik két scan GPIO Hi-Z, CH5 fix LOW.</p>
<div class="display-wrap"><svg viewBox="0 0 1120 500" role="group" aria-label="A valódi STC1000 kijelző elrendezése: két nagy és egy kisebb számjegy, három tizedespont, négy bal oldali jelző és Celsius jel">
<!-- 1. nagy számjegy -->
<g transform="translate(95 52) scale(1.25)">
<polygon class="segment" data-key="D1_a" points="24,8 116,8 106,20 34,20"/><polygon class="segment" data-key="D1_b" points="120,12 132,24 132,105 120,116 110,105 110,24"/>
<polygon class="segment" data-key="D1_c" points="120,124 132,135 132,216 120,228 110,216 110,135"/><polygon class="segment" data-key="D1_d" points="24,232 116,232 106,220 34,220"/>
<polygon class="segment" data-key="D1_e" points="20,124 32,135 32,216 20,228 10,216 10,135"/><polygon class="segment" data-key="D1_f" points="20,12 32,24 32,105 20,116 10,105 10,24"/>
<polygon class="segment" data-key="D1_g" points="24,120 34,108 106,108 116,120 106,132 34,132"/>
</g>
<!-- 2. nagy számjegy -->
<g transform="translate(410 52) scale(1.25)">
<polygon class="segment" data-key="D2_a" points="24,8 116,8 106,20 34,20"/><polygon class="segment" data-key="D2_b" points="120,12 132,24 132,105 120,116 110,105 110,24"/>
<polygon class="segment" data-key="D2_c" points="120,124 132,135 132,216 120,228 110,216 110,135"/><polygon class="segment" data-key="D2_d" points="24,232 116,232 106,220 34,220"/>
<polygon class="segment" data-key="D2_e" points="20,124 32,135 32,216 20,228 10,216 10,135"/><polygon class="segment" data-key="D2_f" points="20,12 32,24 32,105 20,116 10,105 10,24"/>
<polygon class="segment" data-key="D2_g" points="24,120 34,108 106,108 116,120 106,132 34,132"/>
</g>
<!-- 3. kisebb számjegy -->
<g transform="translate(755 158) scale(.82)">
<polygon class="segment" data-key="D3_a" points="24,8 116,8 106,20 34,20"/><polygon class="segment" data-key="D3_b" points="120,12 132,24 132,105 120,116 110,105 110,24"/>
<polygon class="segment" data-key="D3_c" points="120,124 132,135 132,216 120,228 110,216 110,135"/><polygon class="segment" data-key="D3_d" points="24,232 116,232 106,220 34,220"/>
<polygon class="segment" data-key="D3_e" points="20,124 32,135 32,216 20,228 10,216 10,135"/><polygon class="segment" data-key="D3_f" points="20,12 32,24 32,105 20,116 10,105 10,24"/>
<polygon class="segment" data-key="D3_g" points="24,120 34,108 106,108 116,120 106,132 34,132"/>
</g>
<!-- A három tizedespont a fotón látható tényleges pozícióban -->
<circle class="segment" data-key="D1_topdot" cx="355" cy="94" r="13"/>
<circle class="segment" data-key="D1_dp" cx="355" cy="374" r="13"/>
<circle class="segment" data-key="D2_dp" cx="603" cy="374" r="13"/>
<circle class="segment" data-key="D3_dp" cx="879" cy="369" r="11"/>
<!-- A Celsius fokjel külön fizikai szegmens, nem része a C betűnek -->
<circle class="segment" data-key="unit_degree" cx="868" cy="115" r="11"/>
<!-- Bal oldali négy külön jelző: funkciójuk még nincs megfejtve -->
<circle class="segment" data-key="AUX1" cx="35" cy="110" r="13"/>
<circle class="segment" data-key="AUX2" cx="72" cy="110" r="13"/>
<rect class="segment" data-key="AUX3" x="26" y="205" width="60" height="35" rx="1"/>
<circle class="segment" data-key="AUX4" cx="40" cy="374" r="13"/>
<text class="indicator-text" data-key="unit_C" x="1020" y="145" font-size="38">C</text>
</svg></div>
<div class="legend"><span><i class="dot"></i>nincs kiválasztva</span><span><i class="dot active"></i>kiválasztva / világít</span></div>
<div class="controls"><button onclick="clearSelection()">Kijelölés törlése</button><button class="warn" onclick="markNothing()">Semmi nem világít</button><button class="good" onclick="markMultiple()">Több LED világít</button><button class="warn" onclick="stopDrive()">GPIO STOP</button></div>
<p class="status" id="selectionStatus">Nincs kijelölve.</p>
<div class="controls"><button id="prev" onclick="previousStep()">← Előző</button><button class="primary" id="next" onclick="nextStep()">Mentés és következő →</button></div>
</section>
<section class="panel"><div class="step">Mentett azonosítások</div><div class="saved-list" id="savedList">Még nincs mentett lépés.</div>
<div class="controls"><button class="good" onclick="exportJSON()">JSON export</button><button onclick="exportCSV()">CSV export</button><button onclick="undoStep()">Utolsó mentés visszavonása</button><button onclick="resetAll()">Összes törlése</button></div>
<p class="status" id="progress">0 / 210 lépés mentve</p></section>
<section class="panel"><span class="pill">BIZTONSÁGI MÓD</span><p class="note">A 210 lépés a 6 scan GPIO-ból választható mind a 15 négyes csoportot teszteli. Minden csoportnál mind a 14 vegyes HIGH/LOW mintát végigpróbálja (1–3 HIGH és 1–3 LOW); a másik két scan GPIO Hi-Z. GPIO10 (CH5) végig OUTPUT LOW. Az eredeti vezérlő hét kimeneti vezetékét lehetőség szerint válaszd le a kijelzőről. Első próbánál figyeld az áramfelvételt és a melegedést.</p></section>
</main>
<script>
const TOTAL_STEPS=210, STORAGE_KEY="stc1000-led-mapper-ch5low-four-gpio-all-mixed-v1";
const elements=[...document.querySelectorAll("[data-key]")];
let step=0, selected=new Set(), special=null, records=loadRecords();
function loadRecords(){try{return JSON.parse(localStorage.getItem(STORAGE_KEY)||"{}")}catch(e){return {}}}
function persist(){localStorage.setItem(STORAGE_KEY,JSON.stringify(records))}
function labels(){return [...selected].sort()}
function render(){
 const pins=[6,7,0,1,20,21], groupIndex=Math.floor(step/14), highMask=(step%14)+1;
 let idx=0, quad=[];
 outer: for(let i=0;i<3;i++) for(let j=i+1;j<4;j++) for(let k=j+1;k<5;k++) for(let l=k+1;l<6;l++){if(idx++===groupIndex){quad=[i,j,k,l];break outer}}
 const highPins=quad.map((v,p)=>({pin:pins[v],high:(highMask&(1<<p))!==0})).filter(x=>x.high).map(x=>x.pin);
 const lowPins=quad.map((v,p)=>({pin:pins[v],high:(highMask&(1<<p))!==0})).filter(x=>!x.high).map(x=>x.pin);
 document.getElementById("driveInfo").textContent="HIGH: "+highPins.join(", ")+" · LOW: "+lowPins.join(", ")+" · másik 2 scan GPIO Hi-Z · CH5/GPIO10 fix LOW";
 document.getElementById("stepTitle").textContent="Tesztlépés "+(step+1)+" / "+TOTAL_STEPS;
 document.getElementById("prev").disabled=step===0;
 document.getElementById("next").textContent=step===TOTAL_STEPS-1?"Mentés":"Mentés és következő →";
 elements.forEach(el=>el.classList.toggle("selected",selected.has(el.dataset.key)));
 const names=labels();
 document.getElementById("selectionStatus").textContent=special==="none"?"Eredmény: semmi nem világít.":special==="multiple"?"Eredmény: több LED világít.":names.length?"Kijelölve: "+names.join(", "):"Nincs kijelölve.";
 const keys=Object.keys(records).sort((a,b)=>Number(a)-Number(b));
 document.getElementById("savedList").innerHTML=keys.length?keys.map(k=>'<span class="saved">#'+(Number(k)+1)+': '+(records[k].special==="none"?"semmi":records[k].items.join(", ")||"több LED")+"</span>").join(""):"Még nincs mentett lépés.";
 document.getElementById("progress").textContent=keys.length+" / "+TOTAL_STEPS+" lépés mentve";
}
function toggle(key){if(selected.has(key))selected.delete(key);else selected.add(key);special=null;render()}
elements.forEach(el=>el.addEventListener("click",()=>toggle(el.dataset.key)));
function clearSelection(){selected.clear();special=null;render()}
function markNothing(){selected.clear();special="none";render()}
function markMultiple(){special="multiple";render()}
function saveCurrent(){records[String(step)]={step:step+1,items:labels(),special:special,updated_at:new Date().toISOString()};persist()}
async function driveStep(n){try{await fetch("/api/drive?step="+n,{method:"POST"})}catch(e){}}
async function stopDrive(){try{await fetch("/api/stop",{method:"POST"})}catch(e){}}
function loadStep(){const r=records[String(step)];selected=new Set(r?.items||[]);special=r?.special||null;driveStep(step);render()}
function nextStep(){saveCurrent();if(step<TOTAL_STEPS-1)step++;loadStep()}
function previousStep(){if(step>0){saveCurrent();step--;loadStep()}}
function undoStep(){const keys=Object.keys(records).sort((a,b)=>Number(b)-Number(a));if(!keys.length)return;delete records[keys[0]];persist();if(Number(keys[0])===step)loadStep();else render()}
function resetAll(){if(!confirm("Biztosan törlöd az összes mentett azonosítást?"))return;records={};step=0;selected.clear();special=null;persist();render()}
function download(name,type,content){const blob=new Blob([content],{type:type});const url=URL.createObjectURL(blob);const a=document.createElement("a");a.href=url;a.download=name;a.click();URL.revokeObjectURL(url)}
function exportJSON(){download("stc1000-led-map.json","application/json;charset=utf-8",JSON.stringify({format:"stc1000-led-map-v1",exported_at:new Date().toISOString(),steps:Object.values(records).sort((a,b)=>a.step-b.step)},null,2))}
function csvCell(v){return '"'+String(v??"").replace(/"/g,'""')+'"'}
function exportCSV(){const rows=[["step","special","selected_elements","updated_at"]];Object.values(records).sort((a,b)=>a.step-b.step).forEach(r=>rows.push([r.step,r.special,r.items.join(";"),r.updated_at]));download("stc1000-led-map.csv","text/csv;charset=utf-8","\uFEFF"+rows.map(r=>r.map(csvCell).join(",")).join("\r\n"))}
loadStep();
</script></body></html>
)rawliteral";

 
static bool connectNetwork() {
  const bool configured = WIFI_SSID[0] != '\0' &&
                          strcmp(WIFI_SSID, "YOUR_WIFI_SSID") != 0;
  if (configured) {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    const uint32_t started = millis();
    while (WiFi.status() != WL_CONNECTED &&
           millis() - started < WIFI_TIMEOUT_MS) {
      delay(100);
    }
    if (WiFi.status() == WL_CONNECTED) return true;
    WiFi.disconnect(true);
    delay(100);
  }

  // Nincs megadva vagy nem érhető el az otthoni Wi-Fi: saját AP mód.
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  return WiFi.softAP(AP_SSID, AP_PASSWORD);
}

static void handleRoot() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", webpage);
}
void setup() {
  allLinesHiZ();
  if (!connectNetwork()) {
    while (true) { allLinesHiZ(); delay(1000); }
  }
  server.on("/", HTTP_GET, handleRoot);
  server.on("/health", HTTP_GET, [](){
    server.send(200, "text/plain",
      WiFi.getMode() == WIFI_STA ? "STC1000 mapper ready; WiFi client mode"
                                 : "STC1000 mapper ready; WiFi AP mode");
  });
  server.on("/api/drive", HTTP_POST, [](){
    if (!server.hasArg("step")) { server.send(400,"text/plain","missing step"); return; }
    const int step = server.arg("step").toInt();
    uint8_t selected[4], highMask;
    if (!quadForStep(step, selected, highMask)) { server.send(400,"text/plain","invalid step"); return; }
    selectDriveStep(step);
    String message = "Step " + String(step+1) + ": ";
    for (uint8_t p = 0; p < 4; ++p) {
      if (p) message += "; ";
      message += "GPIO" + String(DISPLAY_PINS[selected[p]]) + ((highMask & (1u << p)) ? " HIGH" : " LOW");
    }
    server.send(200,"text/plain",message);
  });
  server.on("/api/stop", HTTP_POST, [](){
    driveRunning = false; activeStep = -1; allLinesHiZ();
    server.send(200,"text/plain","STOP: six scan GPIOs Hi-Z; CH5/GPIO10 LOW");
  });
  server.begin();
}
void loop() {
  server.handleClient();

}
