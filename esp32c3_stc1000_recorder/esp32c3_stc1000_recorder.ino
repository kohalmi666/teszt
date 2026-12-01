/*
  STC1000 seven-channel recorder for ESP32-C3 SuperMini.

  Required platform: Arduino-ESP32 core 3.x (ESP-IDF 5.x), ESP32-C3 board.
  Sampling: GPTimer hardware alarm, ISR callback, one GPIO input register
  read for all seven lines, and a real esp_timer_get_time timestamp for every
  recorded sample. The capture duration remains constant when SAMPLE_INTERVAL_US
  is changed; timestamps are stored as compact 16-bit inter-sample deltas.

  IMPORTANT:
  - Replace the Wi-Fi placeholders below before uploading.
  - If station Wi-Fi does not connect, the device starts its fallback AP.
  - GPIOs are INPUT with no internal pull-up/down, as in the original sketch.
  - This is still software-triggered sampling: GPIO state is sampled when the
    ISR runs, and the saved timestamps expose interrupt latency/jitter.
*/

#include <Arduino.h>
#include <WiFi.h>
#include <string.h>
#include <WebServer.h>

#include "driver/gptimer.h"
#include "esp_attr.h"
#include "esp_timer.h"

// ESP32-C3 SuperMini GPIO mapping. CH1 = bit 0 ... CH7 = bit 6.
static constexpr uint8_t PINS[7] = {6, 7, 0, 1, 10, 20, 21};

// Use 25 us for twice the time resolution. Set this to 50 for the
// original sampling rate; SAMPLE_COUNT automatically preserves capture length.
static constexpr uint32_t SAMPLE_INTERVAL_US = 25;
static constexpr uint32_t CAPTURE_DURATION_US = 1228800;
static_assert(SAMPLE_INTERVAL_US > 0, "SAMPLE_INTERVAL_US must be positive");
static_assert(CAPTURE_DURATION_US % SAMPLE_INTERVAL_US == 0,
              "Capture duration must be an integer number of sample intervals");
static constexpr uint32_t SAMPLE_COUNT =
    CAPTURE_DURATION_US / SAMPLE_INTERVAL_US;

// Set these values locally. Do not commit real Wi-Fi credentials to Git.
static const char* WIFI_SSID = "YOUR_WIFI_SSID";
static const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Used only when station mode is not configured or cannot connect.
// Change this password before deployment; WPA2 AP password must be >= 8 chars.
static const char* FALLBACK_AP_SSID = "STC1000-Recorder";
static const char* FALLBACK_AP_PASSWORD = "CHANGE-ME-1234";

static constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 12000;
static constexpr uint32_t JSON_CHUNK_LIMIT = 3000;

WebServer server(80);

// Compact storage: one byte per seven-channel mask + two bytes per
// measured inter-sample interval. At 25 us this is about 144 KB total,
// versus about 240 KB if 32-bit absolute timestamps were stored.
static uint8_t samples[SAMPLE_COUNT];
static uint16_t sampleDeltasUs[SAMPLE_COUNT];

static gptimer_handle_t sampleTimer = nullptr;
static volatile uint32_t sampleIndex = 0;
static volatile bool capturing = false;
static volatile bool captureDone = false;
static bool timerRunning = false;  // Accessed only from the Arduino task.
static uint32_t previousSampleUs = 0;
static volatile uint32_t timingOverflowCount = 0;

extern const char webpage[] PROGMEM;

// The input GPIO register is sampled once, so all seven channels correspond
// to the same hardware-register read rather than seven separate gpio_get_level
// calls. All configured GPIOs are below 32 on ESP32-C3.
static inline uint8_t IRAM_ATTR packChannels(uint32_t levels) {
  uint8_t value = 0;
  value |= ((levels >> 6)  & 1U) << 0;  // GPIO6  -> CH1
  value |= ((levels >> 7)  & 1U) << 1;  // GPIO7  -> CH2
  value |= ((levels >> 0)  & 1U) << 2;  // GPIO0  -> CH3
  value |= ((levels >> 1)  & 1U) << 3;  // GPIO1  -> CH4
  value |= ((levels >> 10) & 1U) << 4;  // GPIO10 -> CH5
  value |= ((levels >> 20) & 1U) << 5;  // GPIO20 -> CH6
  value |= ((levels >> 21) & 1U) << 6;  // GPIO21 -> CH7
  return value;
}

// GPTimer callbacks execute in interrupt context. Keep this callback short:
// no String, Wi-Fi, WebServer, logging, allocation, or blocking calls.
static bool IRAM_ATTR onSampleAlarm(
    gptimer_handle_t,
    const gptimer_alarm_event_data_t*,
    void*) {
  if (!capturing) {
    return false;
  }

  const uint32_t index = sampleIndex;
  if (index >= SAMPLE_COUNT) {
    capturing = false;
    captureDone = true;
    return false;
  }

  // Capture all channel levels from one GPIO_IN register access.
  const uint32_t gpioLevels = *portInputRegister(0);
  const uint32_t nowUs = static_cast<uint32_t>(esp_timer_get_time());
  const uint32_t deltaUs = nowUs - previousSampleUs;

  samples[index] = packChannels(gpioLevels);
  if (deltaUs > UINT16_MAX) {
    sampleDeltasUs[index] = UINT16_MAX;
    ++timingOverflowCount;
  } else {
    sampleDeltasUs[index] = static_cast<uint16_t>(deltaUs);
  }
  previousSampleUs = nowUs;

  const uint32_t nextIndex = index + 1;
  sampleIndex = nextIndex;

  if (nextIndex >= SAMPLE_COUNT) {
    capturing = false;
    captureDone = true;
  }

  return false;
}

static bool calculateTimingStats(
    uint32_t count,
    uint32_t& minimumUs,
    uint32_t& maximumUs,
    double& meanUs,
    uint32_t& outsideTolerance) {
  if (count < 2) {
    return false;
  }

  uint32_t minimum = UINT32_MAX;
  uint32_t maximum = 0;
  uint64_t sum = 0;
  uint32_t outside = 0;

  for (uint32_t i = 1; i < count; ++i) {
    const uint32_t delta = sampleDeltasUs[i];
    if (delta < minimum) minimum = delta;
    if (delta > maximum) maximum = delta;
    sum += delta;

    // Count observed intervals outside the nominal 50 us +/- 5 us window.
    if (delta + 5 < SAMPLE_INTERVAL_US ||
        delta > SAMPLE_INTERVAL_US + 5) {
      ++outside;
    }
  }

  minimumUs = minimum;
  maximumUs = maximum;
  meanUs = static_cast<double>(sum) / static_cast<double>(count - 1);
  outsideTolerance = outside;
  return true;
}

static void stopTimerWhenComplete() {
  if (captureDone && timerRunning) {
    const esp_err_t err = gptimer_stop(sampleTimer);
    if (err == ESP_OK || err == ESP_ERR_INVALID_STATE) {
      timerRunning = false;
    }
  }
}

static bool initializeSampleTimer() {
  gptimer_config_t timerConfig = {};
  timerConfig.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  timerConfig.direction = GPTIMER_COUNT_UP;
  timerConfig.resolution_hz = 1000000;  // One hardware timer tick = 1 us.
  timerConfig.intr_priority = 0;
  timerConfig.flags.intr_shared = false;

  esp_err_t err = gptimer_new_timer(&timerConfig, &sampleTimer);
  if (err != ESP_OK) {
    return false;
  }

  gptimer_event_callbacks_t callbacks = {};
  callbacks.on_alarm = onSampleAlarm;

  // GPTimer callbacks must be registered before enabling the timer.
  err = gptimer_register_event_callbacks(sampleTimer, &callbacks, nullptr);
  if (err != ESP_OK) {
    return false;
  }

  gptimer_alarm_config_t alarmConfig = {};
  alarmConfig.alarm_count = SAMPLE_INTERVAL_US;
  alarmConfig.reload_count = 0;
  alarmConfig.flags.auto_reload_on_alarm = true;

  err = gptimer_set_alarm_action(sampleTimer, &alarmConfig);
  if (err != ESP_OK) {
    return false;
  }

  err = gptimer_enable(sampleTimer);
  return err == ESP_OK;
}

static bool connectNetwork() {
  const bool stationConfigured =
      WIFI_SSID[0] != '\0' &&
      strcmp(WIFI_SSID, "YOUR_WIFI_SSID") != 0;

  if (stationConfigured) {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    const uint32_t startMs = millis();
    while (WiFi.status() != WL_CONNECTED &&
           millis() - startMs < WIFI_CONNECT_TIMEOUT_MS) {
      delay(100);
    }

    if (WiFi.status() == WL_CONNECTED) {
      return true;
    }

    WiFi.disconnect(true);
    delay(100);
  }

  WiFi.mode(WIFI_AP);
  return WiFi.softAP(FALLBACK_AP_SSID, FALLBACK_AP_PASSWORD);
}

static void handleRoot() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", webpage);
}

static void handleCapture() {
  stopTimerWhenComplete();

  if (capturing || timerRunning) {
    server.send(409, "text/plain", "Busy");
    return;
  }

  sampleIndex = 0;
  captureDone = false;
  timingOverflowCount = 0;
  previousSampleUs = static_cast<uint32_t>(esp_timer_get_time());

  esp_err_t err = gptimer_set_raw_count(sampleTimer, 0);
  if (err != ESP_OK) {
    server.send(500, "text/plain", "Timer counter reset failed");
    return;
  }

  capturing = true;
  err = gptimer_start(sampleTimer);
  if (err != ESP_OK) {
    capturing = false;
    server.send(500, "text/plain", "Timer start failed");
    return;
  }

  timerRunning = true;
  server.sendHeader("Cache-Control", "no-store");
  server.send(202, "text/plain", "Started");
}

static void handleStatus() {
  stopTimerWhenComplete();

  const uint32_t count = sampleIndex;
  const bool done = captureDone;

  String json;
  json.reserve(220);
  json += "{\"done\":";
  json += done ? "true" : "false";
  json += ",\"count\":";
  json += String(count);
  json += ",\"target\":";
  json += String(SAMPLE_COUNT);
  json += ",\"interval_us\":";
  json += String(SAMPLE_INTERVAL_US);

  if (done && count >= 2) {
    uint32_t intervalMinUs = 0;
    uint32_t intervalMaxUs = 0;
    double intervalMeanUs = 0.0;
    uint32_t outsideTolerance = 0;
    if (calculateTimingStats(
            count, intervalMinUs, intervalMaxUs,
            intervalMeanUs, outsideTolerance)) {
      json += ",\"interval_min_us\":";
      json += String(intervalMinUs);
      json += ",\"interval_mean_us\":";
      json += String(intervalMeanUs, 2);
      json += ",\"interval_max_us\":";
      json += String(intervalMaxUs);
      json += ",\"interval_outside_tolerance\":";
      json += String(outsideTolerance);
      json += ",\"timestamp_overflow_count\":";
      json += String(timingOverflowCount);
    }
  }

  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

static void sendNumberArray(const uint32_t count, bool timestamps) {
  String chunk;
  chunk.reserve(JSON_CHUNK_LIMIT + 128);

  uint32_t relativeTimeUs = 0;

  for (uint32_t i = 0; i < count; ++i) {
    if (i != 0) {
      chunk += ',';
    }

    if (timestamps) {
      // The first sample is the time origin; following entries are rebuilt
      // from measured deltas, preserving ISR jitter without 32-bit storage.
      if (i > 0) {
        relativeTimeUs += sampleDeltasUs[i];
      }
      chunk += String(relativeTimeUs);
    } else {
      chunk += String(samples[i]);
    }

    if (chunk.length() >= JSON_CHUNK_LIMIT) {
      server.sendContent(chunk);
      chunk = "";
    }
  }

  if (chunk.length()) {
    server.sendContent(chunk);
  }
}

static void handleData() {
  stopTimerWhenComplete();

  if (!captureDone) {
    server.send(409, "text/plain", "Not ready");
    return;
  }

  const uint32_t total = sampleIndex;
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Sample-Count", String(total));
  server.send(200, "application/json; charset=utf-8", "");

  String prefix;
  prefix.reserve(100);
  prefix = "{\"count\":";
  prefix += String(total);
  prefix += ",\"interval_us\":";
  prefix += String(SAMPLE_INTERVAL_US);
  prefix += ",\"time_us\":[";
  server.sendContent(prefix);

  sendNumberArray(total, true);
  server.sendContent("],\"data\":[");
  sendNumberArray(total, false);
  server.sendContent("]}");
  server.sendContent("");
}

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="hu">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>STC1000 Logic Analyzer</title>
<style>
  body {
    background: #181818;
    color: #f2f2f2;
    font-family: Arial, sans-serif;
    padding: 15px;
  }
  button {
    background: #1687db;
    color: white;
    padding: 14px 20px;
    border: 0;
    border-radius: 6px;
    font-size: 17px;
    margin: 5px 3px;
  }
  button:disabled {
    opacity: .55;
  }
  #download {
    background: #159447;
    display: none;
  }
  canvas {
    width: 100%;
    background: #222;
    margin-top: 20px;
  }
  #status {
    line-height: 1.5;
    overflow-wrap: anywhere;
  }
  #metadata {
    max-width: 900px;
    padding: 12px;
    margin: 14px 0;
    background: #252525;
    border-radius: 8px;
  }
  .fields {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(210px, 1fr));
    gap: 10px;
  }
  label { display: flex; flex-direction: column; gap: 5px; font-size: 14px; }
  input, select {
    box-sizing: border-box;
    width: 100%;
    padding: 9px;
    border-radius: 5px;
    border: 1px solid #666;
    background: #333;
    color: #fff;
    font-size: 15px;
  }
</style>
</head>
<body>
<h2>STC-1000 Logic Analyzer</h2>

<section id="metadata">
  <h3>Mérési körülmények</h3>
  <div class="fields">
    <label>Kijelzett hőmérséklet (°C)<input id="displayTemp" type="number" step="0.1" placeholder="pl. 21.4"></label>
    <label>Beállított hőmérséklet (°C)<input id="setpointTemp" type="number" step="0.1" placeholder="ha ismert"></label>
    <label>Üzemmód<select id="mode"><option value="COOL">COOL</option><option value="HEAT">HEAT</option><option value="SET">SET / beállítás</option><option value="UNKNOWN" selected>Ismeretlen</option></select></label>
    <label>COOL LED<select id="coolLed"><option value="ON">Folyamatosan világít</option><option value="OFF">Nem világít</option><option value="BLINK">Villog</option><option value="UNKNOWN" selected>Nem figyeltem meg</option></select></label>
    <label>HEAT LED<select id="heatLed"><option value="ON">Világít</option><option value="OFF">Nem világít</option><option value="BLINK">Villog</option><option value="UNKNOWN" selected>Nem figyeltem meg</option></select></label>
    <label>SET LED<select id="setLed"><option value="ON">Világít</option><option value="OFF">Nem világít</option><option value="BLINK">Villog</option><option value="UNKNOWN" selected>Nem figyeltem meg</option></select></label>
    <label>Kompresszor<select id="compressor"><option value="RUNNING">Működik</option><option value="STOPPED">Áll</option><option value="UNKNOWN" selected>Ismeretlen</option></select></label>
    <label>Környezeti hőmérséklet (°C)<input id="ambientTemp" type="number" step="0.1" placeholder="opcionális"></label>
    <label>Megjegyzés<input id="notes" type="text" maxlength="240" placeholder="pl. stabil állapot, mérési körülmények"></label>
  </div>
</section>
<button id="captureButton" onclick="capture()">CAPTURE</button>
<button id="download" onclick="downloadCSV()">CSV LETÖLTÉSE</button>

<p id="status">Kész.</p>
<canvas id="chart" width="1200" height="600"></canvas>

<script>
let lastData = null;
let lastTimesUs = null;
let lastIntervalUs = 25;
let lastMetadata = null;
let lastTiming = null;

function readMetadata() {
  const value = id => document.getElementById(id).value.trim();
  return {
    capture_datetime_utc: new Date().toISOString(),
    display_temperature_c: value("displayTemp"),
    setpoint_temperature_c: value("setpointTemp"),
    operating_mode: value("mode"),
    cool_led: value("coolLed"),
    heat_led: value("heatLed"),
    set_led: value("setLed"),
    compressor_state: value("compressor"),
    ambient_temperature_c: value("ambientTemp"),
    notes: value("notes")
  };
}

const statusElement = document.getElementById("status");
const captureButton = document.getElementById("captureButton");
const downloadButton = document.getElementById("download");

async function capture() {
  captureButton.disabled = true;
  downloadButton.style.display = "none";
  lastData = null;
  lastTimesUs = null;
  lastMetadata = readMetadata();
  lastTiming = null;
  statusElement.innerText = "Mintavételezés...";

  try {
    const startResponse = await fetch("/capture", {cache: "no-store"});
    if (!startResponse.ok) {
      throw new Error("A mérés nem indítható (HTTP " + startResponse.status + ")");
    }

    const deadline = Date.now() + 20000;
    let state;

    while (true) {
      await new Promise(resolve => setTimeout(resolve, 150));
      const response = await fetch("/status", {cache: "no-store"});
      if (!response.ok) {
        throw new Error("Állapotlekérdezési hiba (HTTP " + response.status + ")");
      }

      state = await response.json();
      statusElement.innerText = "Mintavétel: " + state.count + " / " +
        (state.target || "…");

      if (state.done) break;
      if (Date.now() > deadline) {
        throw new Error("A mintavétel időtúllépés miatt nem fejeződött be");
      }
    }

    const dataResponse = await fetch("/data", {cache: "no-store"});
    if (!dataResponse.ok) {
      throw new Error("Adatletöltési hiba (HTTP " + dataResponse.status + ")");
    }

    const result = await dataResponse.json();
    if (!Array.isArray(result.data) || !Array.isArray(result.time_us) ||
        result.data.length !== result.count ||
        result.time_us.length !== result.count) {
      throw new Error("Hibás vagy hiányos mérési adat");
    }

    lastData = result.data;
    lastTimesUs = result.time_us;
    lastIntervalUs = result.interval_us || 25;
    lastTiming = {
      sample_interval_us: result.interval_us,
      interval_min_us: state.interval_min_us ?? "",
      interval_mean_us: state.interval_mean_us ?? "",
      interval_max_us: state.interval_max_us ?? "",
      interval_outside_tolerance: state.interval_outside_tolerance ?? "",
      timestamp_overflow_count: state.timestamp_overflow_count ?? ""
    };

    draw(lastData, lastTimesUs);

    const durationMs = result.count > 1
      ? (lastTimesUs[result.count - 1] - lastTimesUs[0]) / 1000
      : 0;

    let message = "Minták: " + result.count +
      " | Mért időtartam: " + durationMs.toFixed(2) + " ms";

    if (state.interval_min_us !== undefined) {
      message += " | Δt min/átlag/max: " +
        state.interval_min_us + "/" +
        Number(state.interval_mean_us).toFixed(2) + "/" +
        state.interval_max_us + " µs";
      message += " | ±5 µs tűrésen kívül: " +
        state.interval_outside_tolerance;
      if (state.timestamp_overflow_count) {
        message += " | időbélyeg-túlcsordulás: " +
          state.timestamp_overflow_count;
      }
    }

    statusElement.innerText = message;
    downloadButton.style.display = "inline-block";
  } catch (error) {
    statusElement.innerText = "Hiba: " + error.message;
  } finally {
    captureButton.disabled = false;
  }
}

function downloadCSV() {
  if (!lastData || !lastTimesUs) {
    alert("Nincs letölthető mérés!");
    return;
  }

  const metadata = lastMetadata || readMetadata();
  const timing = lastTiming || {};
  const metaHeaders = [
    "Capture_datetime_utc", "Display_temperature_C", "Setpoint_temperature_C",
    "Operating_mode", "COOL_LED", "HEAT_LED", "SET_LED", "Compressor_state",
    "Ambient_temperature_C", "Notes", "Sample_interval_us", "Interval_min_us",
    "Interval_mean_us", "Interval_max_us", "Intervals_outside_tolerance",
    "Timestamp_overflow_count"
  ];
  const metaValues = [
    metadata.capture_datetime_utc || "", metadata.display_temperature_c, metadata.setpoint_temperature_c,
    metadata.operating_mode, metadata.cool_led, metadata.heat_led, metadata.set_led,
    metadata.compressor_state, metadata.ambient_temperature_c, metadata.notes,
    timing.sample_interval_us ?? lastIntervalUs, timing.interval_min_us ?? "",
    timing.interval_mean_us ?? "", timing.interval_max_us ?? "",
    timing.interval_outside_tolerance ?? "", timing.timestamp_overflow_count ?? ""
  ];
  const csvCell = value => '"' + String(value ?? "").replace(/"/g, '""') + '"';
  let csv = ["Sample", "Time_us", ...Array.from({length: 7}, (_, i) => "CH" + (i + 1)), ...metaHeaders].join(",") + "\n";

  for (let i = 0; i < lastData.length; i++) {
    const value = lastData[i];
    const row = [i, lastTimesUs[i]];
    for (let ch = 0; ch < 7; ch++) row.push((value >> ch) & 1);
    row.push(...metaValues);
    csv += row.map(csvCell).join(",") + "\n";
  }

  const blob = new Blob(
    ["\uFEFF" + csv],
    {type: "text/csv;charset=utf-8;"}
  );
  const url = URL.createObjectURL(blob);
  const link = document.createElement("a");
  link.href = url;
  link.download = "stc1000_capture.csv";
  document.body.appendChild(link);
  link.click();
  link.remove();
  setTimeout(() => URL.revokeObjectURL(url), 2000);
}

function draw(data, timeUs) {
  const canvas = document.getElementById("chart");
  const ctx = canvas.getContext("2d");
  ctx.clearRect(0, 0, canvas.width, canvas.height);

  const colors = [
    "#ff5555", "#55dd77", "#5599ff", "#ffff55",
    "#dd77ff", "#55dddd", "#ff9955"
  ];

  const left = 65;
  const width = 1110;
  const row = 80;
  const firstTime = timeUs.length ? timeUs[0] : 0;
  const span = timeUs.length > 1
    ? Math.max(1, timeUs[timeUs.length - 1] - firstTime)
    : 1;

  for (let ch = 0; ch < 7; ch++) {
    const y = 25 + ch * row;

    ctx.strokeStyle = "#555";
    ctx.beginPath();
    ctx.moveTo(left, y + 45);
    ctx.lineTo(1190, y + 45);
    ctx.stroke();

    ctx.fillStyle = colors[ch];
    ctx.font = "18px Arial";
    ctx.fillText("CH" + (ch + 1), 10, y + 35);

    ctx.beginPath();
    ctx.strokeStyle = colors[ch];
    ctx.lineWidth = 2;

    for (let i = 0; i < data.length; i++) {
      const x = left + ((timeUs[i] - firstTime) / span) * width;
      const bit = (data[i] >> ch) & 1;
      const level = bit ? y + 15 : y + 65;

      if (i === 0) {
        ctx.moveTo(x, level);
      } else {
        const previousBit = (data[i - 1] >> ch) & 1;
        const previousLevel = previousBit ? y + 15 : y + 65;
        ctx.lineTo(x, previousLevel);
        if (previousBit !== bit) {
          ctx.lineTo(x, level);
        }
      }
    }
    ctx.stroke();
  }
}
</script>
</body>
</html>
)rawliteral";

void setup() {
  for (uint8_t i = 0; i < 7; ++i) {
    pinMode(PINS[i], INPUT);
  }

  if (!initializeSampleTimer()) {
    // Timer initialization is essential; do not silently run a false capture.
    while (true) {
      delay(1000);
    }
  }

  if (!connectNetwork()) {
    while (true) {
      delay(1000);
    }
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/capture", HTTP_GET, handleCapture);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/data", HTTP_GET, handleData);
  server.begin();
}

void loop() {
  stopTimerWhenComplete();
  server.handleClient();
  delay(1);
}
