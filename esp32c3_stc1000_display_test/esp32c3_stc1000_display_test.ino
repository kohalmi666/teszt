/*
  STC-1000 kijelzo GPIO tesztfirmware
  Target: ESP32-C3 SuperMini, Arduino-ESP32 core 3.x

  A firmware 7 vezetek mind a 42 iranyitott parjat egyenkent teszteli.
  Egyetlen par aktiv egyszerre; allithato 100-400 us impulzus 4000 us-onkent (2.5-10% duty).
  Bootkor es letiltott allapotban minden kijelzo-GPIO nagyimpedancias bemenet.

  Nincs kommunikacios debug. A GPIO20 es GPIO21 kijelzovezetekkent vannak hasznalva.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "p.c"
#include <esp_timer.h>
#include <driver/gpio.h>

static constexpr uint8_t LINE_COUNT = 7;
static constexpr uint32_t FRAME_PERIOD_US = 4000;
static constexpr uint32_t DEFAULT_PULSE_WIDTH_US = 100;
static constexpr uint32_t MIN_PULSE_WIDTH_US = 100;
static constexpr uint32_t MAX_PULSE_WIDTH_US = 400; // 10% duty at 4 ms

static const int8_t DISPLAY_PINS[LINE_COUNT] = {6, 7, 0, 1, 10, 20, 21};

static constexpr uint32_t WIFI_TIMEOUT_MS = 20000;

static WebServer server(80);
static esp_timer_handle_t frameTimer = nullptr;
static esp_timer_handle_t pulseOffTimer = nullptr;

static volatile bool driveEnabled = false;
static volatile uint8_t sourceLine = 0;
static volatile uint8_t sinkLine = 1;
static volatile uint32_t pulseWidthUs = DEFAULT_PULSE_WIDTH_US;
static bool timerReady = false;
static volatile uint32_t pulseCount = 0;

static void allHiZ() {
  for (uint8_t i = 0; i < LINE_COUNT; ++i) {
    gpio_set_direction((gpio_num_t)DISPLAY_PINS[i], GPIO_MODE_INPUT);
  }
}

static bool validPair(uint8_t source, uint8_t sink) {
  return source < LINE_COUNT && sink < LINE_COUNT && source != sink;
}

static void switchAllHiZ(void*) {
  allHiZ();
}

static void pulseFrame(void*) {
  allHiZ();

  if (!driveEnabled) return;

  const uint8_t srcLine = sourceLine;
  const uint8_t snkLine = sinkLine;
  if (!validPair(srcLine, snkLine)) return;

  const gpio_num_t src = (gpio_num_t)DISPLAY_PINS[srcLine];
  const gpio_num_t snk = (gpio_num_t)DISPLAY_PINS[snkLine];

  // Eloszor bemenetkent beallitjuk a kimeneti reteszeket, utana engedelyezzuk
  // a ket kimenetet. A tobbi ot vezetek vegig Hi-Z marad.
  gpio_set_level(src, 1);
  gpio_set_level(snk, 0);
  gpio_set_direction(src, GPIO_MODE_OUTPUT);
  gpio_set_direction(snk, GPIO_MODE_OUTPUT);

  ++pulseCount;
  esp_timer_start_once(pulseOffTimer, pulseWidthUs);
}

static void stopDrive() {
  driveEnabled = false;
  allHiZ();
}

static const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html lang="hu"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#111827"><title>STC-1000 GPIO teszt</title>
<style>
*{box-sizing:border-box}body{margin:0;padding:16px;background:#111827;color:#f9fafb;font:16px/1.45 system-ui,sans-serif}
main{max-width:680px;margin:auto}section{background:#1f2937;border:1px solid #374151;border-radius:14px;padding:16px;margin:12px 0}
h1{font-size:1.45rem;margin:0 0 6px}.muted{color:#9ca3af;font-size:14px}
label{display:block;margin:12px 0 5px}select{width:100%;padding:12px;border-radius:9px;background:#111827;color:white;border:1px solid #4b5563;font-size:16px}
button{border:0;border-radius:10px;padding:13px 16px;font-size:15px;font-weight:700;color:white;background:#2563eb;margin:6px 5px 0 0}
button.stop{background:#b91c1c}button:disabled{opacity:.45}
.status{white-space:pre-wrap;background:#111827;border-radius:9px;padding:12px;font:13px/1.5 ui-monospace,monospace}
.grid{display:grid;grid-template-columns:repeat(7,1fr);gap:5px;margin-top:12px}
.cell{background:#374151;border-radius:7px;padding:9px 2px;text-align:center;font-size:13px}
.warn{color:#fbbf24;font-weight:700}
</style></head><body><main>
<h1>STC-1000 kijelző – GPIO teszt</h1>
<p class="muted">ESP32-C3 SuperMini · 7 vezeték · 42 irányított pár</p>
<section>
<b>Vezetékpár kiválasztása</b>
<label for="src">Forrás (HIGH, GPIO)</label><select id="src"></select>
<label for="snk">Nyelő (LOW, GPIO)</label><select id="snk"></select>
<label for="pulse">Kitöltés: <span id="dutyValue">2.5%</span> · impulzus: <span id="pulseValue">100 µs</span></label>
<input id="pulse" type="range" min="100" max="400" step="25" value="100" style="width:100%;accent-color:#3b82f6">
<div><button id="start" onclick="startTest()">Kiválasztott pár indítása</button>
<button class="stop" onclick="stopTest()">AZONNALI LEÁLLÍTÁS</button></div>
<p class="muted">A kiválasztott pár a beállított ideig aktív minden 4 ms-os ciklusban. Állítható tartomány: 100–400 µs (2,5–10%). A másik öt vezeték bemenet / Hi-Z. Alapérték 100 µs; csak kis lépésekben emeld.</p>
<div class="grid" id="pairs"></div>
</section>
<section>
<b>Firmware állapot</b><p id="status" class="status">Állapot lekérdezése…</p>
<button onclick="refresh()">Frissítés</button>
</section>
<section>
<p class="warn">FONTOS ELEKTROMOS FELTÉTEL</p>
<p class="muted">A kijelző hét vonalát az eredeti vezérlő kimeneteiről elektromosan le kell választani, vagy az eredeti vezérlőt olyan állapotba kell hozni, amely garantáltan nem hajtja ezeket a vonalakat. Közös GND szükséges. A VCC/GND felé mért nagy ellenállás önmagában nem bizonyítja az LED-ek soros áramkorlátozását. Első próbánál figyeld az áramfelvételt és a melegedést; rendellenességnél azonnal állítsd le.</p>
</section></main>
<script>
const pins=[6,7,0,1,10,20,21];
const src=document.getElementById('src'),snk=document.getElementById('snk');
pins.forEach((p,i)=>{src.add(new Option('CH'+(i+1)+' · GPIO'+p,i));snk.add(new Option('CH'+(i+1)+' · GPIO'+p,i));});
src.value='0';snk.value='1';
const pulse=document.getElementById('pulse');
function showDuty(){const us=Number(pulse.value);document.getElementById('pulseValue').textContent=us+' µs';document.getElementById('dutyValue').textContent=(us/4000*100).toFixed(2).replace(/0+$/,'').replace(/\\.$/,'')+'%'}
pulse.addEventListener('input',showDuty);showDuty();
function updatePairGrid(){const box=document.getElementById('pairs');box.innerHTML='';pins.forEach((p,i)=>pins.forEach((q,j)=>{if(i===j)return;const d=document.createElement('div');d.className='cell';d.textContent=''+(i+1)+' → '+(j+1);box.appendChild(d)}))}
async function startTest(){if(src.value===snk.value){alert('A forrás és a nyelő nem lehet ugyanaz.');return}
const r=await fetch('/api/start?src='+src.value+'&snk='+snk.value+'&pulse_us='+pulse.value,{method:'POST'});document.getElementById('status').textContent=await r.text();refresh()}
async function stopTest(){const r=await fetch('/api/stop',{method:'POST'});document.getElementById('status').textContent=await r.text();refresh()}
async function refresh(){try{document.getElementById('status').textContent=await(await fetch('/api/status',{cache:'no-store'})).text()}catch(e){document.getElementById('status').textContent='Kapcsolati hiba'}}
updatePairGrid();refresh();setInterval(refresh,2000);
</script></body></html>
)HTML";

static void handleStatus() {
  char body[400];
  const bool enabled = driveEnabled;
  const uint8_t src = sourceLine;
  const uint8_t snk = sinkLine;
  const uint32_t pulseUs = pulseWidthUs;
  snprintf(body, sizeof(body),
    "timer_ready=%s\ndrive_enabled=%s\nsource=CH%u GPIO%d\nsink=CH%u GPIO%d\npulse_width_us=%lu\nframe_period_us=%lu\nduty_percent=%.2f\npulse_count=%lu\nall_other_lines=Hi-Z\n",
    timerReady ? "true" : "false",
    enabled ? "true" : "false",
    (unsigned)(src + 1), DISPLAY_PINS[src],
    (unsigned)(snk + 1), DISPLAY_PINS[snk],
    (unsigned long)pulseUs,
    (unsigned long)FRAME_PERIOD_US,
    (double)pulseUs * 100.0 / FRAME_PERIOD_US,
    (unsigned long)pulseCount);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain; charset=utf-8", body);
}

static bool connectNetwork() {
  if (WIFI_SSID[0] == '\0' || WIFI_PASSWORD[0] == '\0') {

    return false;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < WIFI_TIMEOUT_MS) {

    delay(250);
  }

  if (WiFi.status() != WL_CONNECTED) {

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    return false;
  }

  return true;
}

void setup() {

  delay(300);

  // Minden kijelzovonal nagyimpedancias allapotban indul, belso felhuzas nelkul.
  for (uint8_t i = 0; i < LINE_COUNT; ++i) {
    gpio_set_pull_mode((gpio_num_t)DISPLAY_PINS[i], GPIO_FLOATING);
  }
  allHiZ();

  esp_timer_create_args_t offArgs = {};
  offArgs.callback = &switchAllHiZ;
  offArgs.name = "display_hiz";
  if (esp_timer_create(&offArgs, &pulseOffTimer) != ESP_OK) {
    timerReady = false;
    return;
  }

  esp_timer_create_args_t frameArgs = {};
  frameArgs.callback = &pulseFrame;
  frameArgs.name = "display_pulse";
  if (esp_timer_create(&frameArgs, &frameTimer) != ESP_OK) {
    timerReady = false;
    return;
  }

  if (!connectNetwork()) {
    allHiZ();
    timerReady = false;
    return;
  }

  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", PAGE);
  });

  server.on("/api/status", HTTP_GET, handleStatus);

  server.on("/api/start", HTTP_POST, []() {
    if (!timerReady) {
      server.send(503, "text/plain", "Hiba: az idozitok nem indultak el.");
      return;
    }
    if (!server.hasArg("src") || !server.hasArg("snk") || !server.hasArg("pulse_us")) {
      server.send(400, "text/plain", "Hianyzik a forras vagy a nyelo.");
      return;
    }
    const int src = server.arg("src").toInt();
    const int snk = server.arg("snk").toInt();
    const long pulse = server.arg("pulse_us").toInt();
    if (pulse < (long)MIN_PULSE_WIDTH_US || pulse > (long)MAX_PULSE_WIDTH_US ||
        src < 0 || src >= LINE_COUNT || snk < 0 || snk >= LINE_COUNT ||
        src == snk) {
      server.send(400, "text/plain", "Ervenytelen GPIO par.");
      return;
    }

    stopDrive();
    sourceLine = (uint8_t)src;
    sinkLine = (uint8_t)snk;
    pulseWidthUs = (uint32_t)pulse;
    pulseCount = 0;
    driveEnabled = true;
    server.send(200, "text/plain",
      "Teszt elindult: CH" + String(src + 1) + " -> CH" + String(snk + 1) +
      ", impulzus " + String(pulse) + " us (" +
      String((double)pulse * 100.0 / FRAME_PERIOD_US, 2) + "%)");
  });

  server.on("/api/stop", HTTP_POST, []() {
    stopDrive();
    server.send(200, "text/plain", "Leallitva: mind a 7 GPIO Hi-Z.");
  });

  server.begin();

  if (esp_timer_start_periodic(frameTimer, FRAME_PERIOD_US) == ESP_OK) {
    timerReady = true;
  } else {
    timerReady = false;
    stopDrive();
  }
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) server.handleClient();
  delay(1);
}
