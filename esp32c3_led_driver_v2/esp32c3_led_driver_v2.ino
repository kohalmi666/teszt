/*
  STC-1000 LED driver v2 - ESP32-C3, Arduino-ESP32 core 3.x
  Local scan engine: 250 Hz frame target, 50 us scheduler tick.
  IMPORTANT: configure the seven GPIOs and 29 logical LED mappings only
  after confirming the board pinout, display topology, polarity and current.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_timer.h>
#include <driver/gpio.h>

static const char* WIFI_SSID = "YOUR_WIFI_SSID";
static const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
static const char* AP_SSID = "STC1000-LED-Driver";
static const char* AP_PASSWORD = "CHANGE-ME-1234";

static constexpr uint32_t FRAME_US = 4000;  // 250 Hz
static constexpr uint32_t TICK_US = 50;     // 80 ticks per frame
static constexpr uint8_t SLOT_TICKS = 2;    // 100 us nominal LED pulse
static constexpr uint8_t LINE_COUNT = 7;
static constexpr uint8_t LED_COUNT = 29;    // 3*(a-g,dp) + C,F,COOL,HEAT,SET

// Set these to seven verified, output-capable ESP32-C3 GPIO numbers.
// -1 keeps the driver electrically inactive. Do not guess board pin numbers.
static const int8_t DISPLAY_PINS[LINE_COUNT] = {-1,-1,-1,-1,-1,-1,-1};

// Logical LED order:
// D1_a..D1_g,D1_dp, D2_a..D2_g,D2_dp, D3_a..D3_g,D3_dp,
// unit_C, unit_F, COOL, HEAT, SET.
// Each mapping is {source line index, sink line index}; -1 means unmapped.
// Fill only after the actual seven-wire topology and polarity are measured.
struct LedRoute { int8_t source; int8_t sink; };
static const LedRoute LED_ROUTES[LED_COUNT] = {
  {-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},
  {-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},
  {-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1},
  {-1,-1},{-1,-1},{-1,-1},{-1,-1},{-1,-1}
};

// Deliberate second safety gate: set true only after pin/route/current validation.
static constexpr bool COMPILED_DRIVE_PERMISSION = false;
static bool runtimeDriveEnabled = false;
static bool driverConfigValid = false;
static volatile uint32_t frameCounter = 0;
static volatile uint32_t tickCounter = 0;
static volatile uint32_t activeMask = 0;
static esp_timer_handle_t scanTimer = nullptr;
WebServer server(80);

static const char* UI = R"HTML(
<!doctype html><html lang="hu"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>STC-1000 LED driver v2</title><style>
body{font:16px system-ui;background:#111827;color:#f9fafb;margin:0;padding:16px}main{max-width:760px;margin:auto}
section{background:#1f2937;border:1px solid #374151;border-radius:14px;padding:14px;margin:12px 0}
svg{width:100%;height:auto;background:#090d14;border-radius:12px}.seg{fill:#4b2024;stroke:#7f1d1d;cursor:pointer}
.seg.on{fill:#ff3b30;filter:drop-shadow(0 0 5px #f43f5e)}.txt{fill:#fca5a5;font-size:19px;font-weight:bold;cursor:pointer}
.txt.on{fill:white}button{padding:11px 14px;border:0;border-radius:9px;margin:4px;background:#374151;color:white;font-weight:650}
button.primary{background:#2563eb}.warn{background:#9a3412}.muted{color:#9ca3af}.status{white-space:pre-wrap;font-family:monospace;font-size:13px}
</style><main><h2>STC-1000 LED driver v2</h2>
<p class="muted">Kattints a kívánt szegmensekre. A C3 helyben futtatja a 250 Hz-es scan ciklust.</p>
<section><svg viewBox="0 0 650 300">
<g transform="translate(20 10)">
<g id="d1"><polygon class="seg" data-i="0" points="20,5 105,5 96,16 29,16"/><polygon class="seg" data-i="1" points="109,10 120,21 120,91 109,102 100,91 100,21"/><polygon class="seg" data-i="2" points="109,110 120,121 120,191 109,202 100,191 100,121"/><polygon class="seg" data-i="3" points="20,207 105,207 96,196 29,196"/><polygon class="seg" data-i="4" points="16,110 27,121 27,191 16,202 7,191 7,121"/><polygon class="seg" data-i="5" points="16,10 27,21 27,91 16,102 7,91 7,21"/><polygon class="seg" data-i="6" points="20,106 29,96 96,96 105,106 96,116 29,116"/><circle class="seg" data-i="7" cx="137" cy="199" r="8"/></g>
<g transform="translate(205 0)"><polygon class="seg" data-i="8" points="20,5 105,5 96,16 29,16"/><polygon class="seg" data-i="9" points="109,10 120,21 120,91 109,102 100,91 100,21"/><polygon class="seg" data-i="10" points="109,110 120,121 120,191 109,202 100,191 100,121"/><polygon class="seg" data-i="11" points="20,207 105,207 96,196 29,196"/><polygon class="seg" data-i="12" points="16,110 27,121 27,191 16,202 7,191 7,121"/><polygon class="seg" data-i="13" points="16,10 27,21 27,91 16,102 7,91 7,21"/><polygon class="seg" data-i="14" points="20,106 29,96 96,96 105,106 96,116 29,116"/><circle class="seg" data-i="15" cx="137" cy="199" r="8"/></g>
<g transform="translate(410 0)"><polygon class="seg" data-i="16" points="20,5 105,5 96,16 29,16"/><polygon class="seg" data-i="17" points="109,10 120,21 120,91 109,102 100,91 100,21"/><polygon class="seg" data-i="18" points="109,110 120,121 120,191 109,202 100,191 100,121"/><polygon class="seg" data-i="19" points="20,207 105,207 96,196 29,196"/><polygon class="seg" data-i="20" points="16,110 27,121 27,191 16,202 7,191 7,121"/><polygon class="seg" data-i="21" points="16,10 27,21 16,102 7,91 7,21"/><polygon class="seg" data-i="22" points="20,106 29,96 96,96 105,106 96,116 29,116"/><circle class="seg" data-i="23" cx="137" cy="199" r="8"/></g>
<text class="txt" data-i="24" x="10" y="270">°C</text><text class="txt" data-i="25" x="75" y="270">°F</text><text class="txt" data-i="26" x="150" y="270">COOL</text><text class="txt" data-i="27" x="270" y="270">HEAT</text><text class="txt" data-i="28" x="390" y="270">SET</text></g></svg>
<div><button onclick="clearAll()">Minden kikapcsol</button><button class="primary" onclick="apply()">Minta küldése</button><button class="warn" onclick="enable()">GPIO-meghajtás engedélyezése</button><button onclick="disableDrive()">GPIO letiltása</button></div>
<p class="muted">Kiválasztott LED-ek: <span id="count">0</span>/29</p></section>
<section><b>Firmware állapot</b><p id="status" class="status">Lekérdezés…</p><button onclick="getStatus()">Frissítés</button></section>
<p class="muted">A meghajtás csak érvényes, kitöltött GPIO- és LED-útvonal-táblával indulhat. Alapállapotban le van tiltva.</p></main>
<script>
const chosen=new Set();const els=[...document.querySelectorAll('[data-i]')];
function render(){els.forEach(e=>e.classList.toggle('on',chosen.has(+e.dataset.i)));document.getElementById('count').textContent=chosen.size}
els.forEach(e=>e.addEventListener('click',()=>{let i=+e.dataset.i;chosen.has(i)?chosen.delete(i):chosen.add(i);render()}));
function clearAll(){chosen.clear();render();apply()}
async function apply(){let bits=0;chosen.forEach(i=>bits|=(1<<i));let r=await fetch('/api/frame?bits='+bits,{method:'POST'});document.getElementById('status').textContent=await r.text();getStatus()}
async function enable(){let r=await fetch('/api/enable?value=1',{method:'POST'});document.getElementById('status').textContent=await r.text();getStatus()}
async function disableDrive(){let r=await fetch('/api/enable?value=0',{method:'POST'});document.getElementById('status').textContent=await r.text();getStatus()}
async function getStatus(){try{document.getElementById('status').textContent=await (await fetch('/api/status')).text()}catch(e){document.getElementById('status').textContent='Kapcsolati hiba'}}
getStatus();setInterval(getStatus,2000);
</script></html>
)HTML";

static void allHiZ() {
  for (uint8_t i=0;i<LINE_COUNT;i++) {
    if (DISPLAY_PINS[i] >= 0) gpio_set_direction((gpio_num_t)DISPLAY_PINS[i], GPIO_MODE_INPUT);
  }
}
static bool validateConfig() {
  for (uint8_t i=0;i<LINE_COUNT;i++) {
    if (DISPLAY_PINS[i] < 0 || DISPLAY_PINS[i] > 21) return false;
    for (uint8_t j=0;j<i;j++) if (DISPLAY_PINS[i] == DISPLAY_PINS[j]) return false;
  }
  bool any=false;
  for (uint8_t i=0;i<LED_COUNT;i++) {
    const auto r=LED_ROUTES[i];
    if (r.source == -1 && r.sink == -1) continue;
    if (r.source < 0 || r.source >= LINE_COUNT || r.sink < 0 || r.sink >= LINE_COUNT || r.source == r.sink) return false;
    any=true;
  }
  return any;
}
static void driveRoute(uint8_t idx) {
  allHiZ();
  if (!driverConfigValid || !runtimeDriveEnabled || !COMPILED_DRIVE_PERMISSION) return;
  const LedRoute r=LED_ROUTES[idx];
  if (r.source < 0 || r.sink < 0) return;
  const gpio_num_t src=(gpio_num_t)DISPLAY_PINS[(uint8_t)r.source];
  const gpio_num_t snk=(gpio_num_t)DISPLAY_PINS[(uint8_t)r.sink];
  gpio_set_level(src,1); gpio_set_level(snk,0);
  gpio_set_direction(src,GPIO_MODE_OUTPUT);
  gpio_set_direction(snk,GPIO_MODE_OUTPUT);
}
static void scanTick(void*) {
  const uint32_t t=tickCounter++;
  const uint8_t frameTick=t % (FRAME_US/TICK_US);
  if (frameTick == 0) frameCounter++;
  allHiZ();
  if (!driverConfigValid || !runtimeDriveEnabled || !COMPILED_DRIVE_PERMISSION) return;
  const uint8_t slot=frameTick/SLOT_TICKS;
  if (slot >= LED_COUNT) return;
  const uint32_t mask=activeMask;
  if (mask & (1UL<<slot)) driveRoute(slot);
}
static void sendStatus() {
  char b[256];
  snprintf(b,sizeof(b),
    "frame_hz_target=250\nframe_count=%lu\ntick_us=50\nslot_us=100\nconfig_valid=%s\ncompiled_drive_permission=%s\nruntime_drive_enabled=%s\nactive_mask=0x%08lX\n",
    (unsigned long)frameCounter,driverConfigValid?"true":"false",
    COMPILED_DRIVE_PERMISSION?"true":"false",runtimeDriveEnabled?"true":"false",
    (unsigned long)activeMask);
  server.send(200,"text/plain; charset=utf-8",b);
}
static bool connectNetwork() {
  if (WIFI_SSID[0] && strcmp(WIFI_SSID,"YOUR_WIFI_SSID")!=0) {
    WiFi.mode(WIFI_STA); WiFi.setSleep(false); WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
    uint32_t start=millis(); while(WiFi.status()!=WL_CONNECTED && millis()-start<12000) delay(100);
    if(WiFi.status()==WL_CONNECTED) return true;
    WiFi.disconnect(true); delay(100);
  }
  WiFi.mode(WIFI_AP); return WiFi.softAP(AP_SSID,AP_PASSWORD);
}
void setup() {
  Serial.begin(115200);
  allHiZ();
  driverConfigValid=validateConfig();
  esp_timer_create_args_t args={}; args.callback=&scanTick; args.name="led_scan";
  esp_err_t e=esp_timer_create(&args,&scanTimer);
  if(e==ESP_OK) esp_timer_start_periodic(scanTimer,TICK_US);
  connectNetwork();
  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",UI);});
  server.on("/api/status",HTTP_GET,sendStatus);
  server.on("/api/frame",HTTP_POST,[]{
    if(server.hasArg("bits")) activeMask=(uint32_t)strtoul(server.arg("bits").c_str(),nullptr,10)&0x1FFFFFFFUL;
    server.send(200,"text/plain", "Logikai kijelzőminta átvéve.");
  });
  server.on("/api/enable",HTTP_POST,[]{
    bool request=server.arg("value")=="1";
    runtimeDriveEnabled=request && driverConfigValid && COMPILED_DRIVE_PERMISSION;
    if(!runtimeDriveEnabled) allHiZ();
    server.send(200,"text/plain",runtimeDriveEnabled?"GPIO scan engedélyezve.":"GPIO scan tiltva: konfiguráció vagy fordítási engedély hiányzik.");
  });
  server.begin();
  Serial.print("STC1000 v2: http://");
  Serial.println(WiFi.getMode()==WIFI_AP?WiFi.softAPIP():WiFi.localIP());
}
void loop(){server.handleClient();delay(1);}
