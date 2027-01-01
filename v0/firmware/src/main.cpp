// SPDX-License-Identifier: GPL-3.0-only
#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include "machine.h"
#include "log_store.h"
#include "screen_bridge.h"
#include "secrets.h"
#include "web_page.h"

static_assert(sizeof(AP_PASSWORD) > 8, "Set AP_PASSWORD in include/secrets.h to 8 characters or more");
constexpr int PIN_RS485_TX = 17, PIN_RS485_RX = 18, PIN_PUMP = 5, PIN_STOP = 6, PIN_SCREEN_TX = 15, PIN_SCREEN_RX = 16;

struct BoardHal : Hal {
  bool level = false;
  void write(const uint8_t* d, size_t n) override { Serial1.write(d, n); }
  int read() override { return Serial1.read(); }
  void pumpEdge() override { level = !level; digitalWrite(PIN_PUMP, level); }
  bool stopClosed() override { return digitalRead(PIN_STOP) == LOW; }
};
static BoardHal hal;
static Machine machine(hal);
static WebServer web(80);
static QueueHandle_t commands;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static Status latest;
static constexpr unsigned REP_COUNT = 32;
static RepStats recent[REP_COUNT];

static void controlTask(void*) {
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    Command c;
    while (!saving && xQueueReceive(commands, &c, 0) == pdTRUE) machine.command(c, millis());
    machine.tick(micros(), millis());
    const Status s = machine.status();
    logTick(machine,s,millis());
    portENTER_CRITICAL(&lock);
    if (!s.rowing && s.reps && (latest.setId != s.setId || latest.reps != s.reps))
      recent[(s.reps-1)%REP_COUNT] = s.lastRep;
    latest = s;
    portEXIT_CRITICAL(&lock);
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(1));
  }
}
// Another web page open on the phone cannot send this header without permission, so it cannot drive the machine.
static bool ours() { if (web.hasHeader("X-Trainer")) return true; web.send(403, "text/plain", "no"); return false; }
static bool post(const Command& c) { return xQueueSend(commands, &c, 0) == pdTRUE; }
static Status now() { portENTER_CRITICAL(&lock); const Status s = latest; portEXIT_CRITICAL(&lock); return s; }

// The screen has its own task: a slow phone must never delay a STOP pressed on the machine. Without a screen it just talks to nobody.
static void screenTask(void*) {
  static screen::Reader reader; static char line[screen::MAX_LINE]; uint32_t sent = 0;
  for (;;) {
    screen::Ask ask;
    while (Serial2.available()) if (reader.feed(Serial2.read()) && reader.parse(ask)) post(commandOf(ask));
    if (millis() - sent >= 100) { sent = millis(); const int n = screen::write(line, lookOf(now())); if (n && Serial2.availableForWrite() >= n) Serial2.write(reinterpret_cast<uint8_t*>(line), n); }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

static void sendStatus() {
  if (!ours()) return;
  Command seen; post(seen);
  const Status s = now();
  static char b[700];
  snprintf(b, sizeof b,
    "{\"travelLimit\":%.3f,\"state\":\"%s\",\"problem\":\"%s\",\"refused\":\"%s\",\"zero\":%d,\"row\":%d,\"letGo\":%d,\"gate\":%d,\"eased\":%d,\"learn\":%d,\"kg\":%.1f,\"target\":%.1f,\"max\":%.1f,"
    "\"m\":%.3f,\"mps\":%.2f,\"reps\":%u,\"watts\":%.0f,\"spm\":%.1f,\"volts\":%.0f,\"driveC\":%.0f,\"motorC\":%.0f,\"motorTempFitted\":%d,\"load\":%.0f,\"heat\":%.2f,\"cooldownS\":%u,\"counts\":%ld,\"busErrors\":%u,\"setId\":%u,\"mode\":%u,\"distance\":%.2f,\"goal\":%u,\"secondsGoal\":%u,\"elapsed\":%u}",
    config::MAX_TRAVEL_M, s.state, s.problem ? s.problem : "", s.refused ? s.refused : "", s.referenced, s.rowing, s.letGo, s.gate, s.eased, s.learning, s.kg, s.targetKg, s.maxKg,
    s.posM, s.mps, unsigned(s.reps), s.watts, s.spm, s.volts, s.driveC, s.motorC, config::MOTOR_TEMP_FITTED, s.loadPercent, s.heat, unsigned(s.cooldownS), long(s.counts), unsigned(s.busErrors), unsigned(s.setId), unsigned(s.mode), s.distance, unsigned(s.distanceGoal), unsigned(s.secondsGoal), unsigned(s.elapsedMs));
  web.send(200, "application/json", b);
}
static void receiveCommand() {
  if (!ours()) return;
  const String op = web.arg("op"); Command c;
  if (op == "stop") c.op = Command::Op::Stop;
  else if (op == "zero") c.op = Command::Op::FindZero;
  else if (op == "reset") c.op = Command::Op::Reset;
  else if (op == "weight" && web.hasArg("kg")) { c.op = Command::Op::Weight; c.kg = web.arg("kg").toFloat(); }
  else if (op == "start") {
    c.op = Command::Op::Start; c.row = web.arg("mode") == "row"; c.kg = web.arg("kg").toFloat();
    if (!c.row && !kinetiq::parseMode(web.arg("mode").c_str(), c.mode)) { web.send(400, "text/plain", "mode"); return; }
    auto number = [](const String& name, long low, long high, long fallback) {
      if (!web.hasArg(name)) return fallback;
      const String value = web.arg(name);
      char* end; const long n = strtol(value.c_str(), &end, 10);
      return *end || end == value.c_str() || n < low || n > high ? -1L : n;
    };
    const long cm = number("minCm",5,100,10), peak = number("peak",20,80,50);
    const long goal = number("distanceGoal",0,10000,0), split = number("split",0,1,0);
    const long seconds = number("secondsGoal",0,3600,0);
    if (seconds<0 || cm<0 || peak<0 || goal<0 || split<0) { web.send(400,"text/plain","settings"); return; }
    c.minCm=cm; c.peak=peak; c.distanceGoal=goal; c.secondsGoal=seconds; c.split=split;
    if (c.mode == kinetiq::Mode::Custom) {
      for (int i=0;i<5;i++) {
        const long point = number(String("p")+i,20,200,-1);
        const long back = c.split ? number(String("q")+i,20,200,-1) : point;
        if (point<0 || back<0) { web.send(400,"text/plain","curve"); return; }
        c.curve.point[i] = point; c.back.point[i] = back;
      }
    }
    if (web.hasArg("percent")) c.percent = web.arg("percent").toFloat();
    c.reps = uint16_t(constrain(web.arg("reps").toInt(), 0L, 100L));
    c.gear = uint8_t(constrain(web.arg("gear").toInt(), 0L, 255L)); c.drag = uint8_t(constrain(web.arg("drag").toInt(), 0L, 255L));
  } else { web.send(400, "text/plain", "op"); return; }
  web.send(post(c) ? 200 : 503, "text/plain", "");
}

void setup() {
  pinMode(PIN_PUMP, OUTPUT); digitalWrite(PIN_PUMP, LOW); pinMode(PIN_STOP, INPUT_PULLUP);
  Serial.begin(115200);
  Serial1.begin(115200, SERIAL_8N1, PIN_RS485_RX, PIN_RS485_TX); Serial1.setRxTimeout(1);   // the drive's factory speed
  openLog();
  commands = xQueueCreate(8, sizeof(Command));
  // Above everything else on this core. If it stops for any reason, so do the pulses on PIN_PUMP, and the motor is off.
  xTaskCreatePinnedToCore(controlTask, "control", 8192, nullptr, 20, nullptr, 1);
  Serial2.setTxBufferSize(512); Serial2.setRxBufferSize(512); Serial2.begin(screen::BAUD, SERIAL_8N1, PIN_SCREEN_RX, PIN_SCREEN_TX);
  xTaskCreatePinnedToCore(screenTask, "screen", 4096, nullptr, 5, nullptr, 0);
  WiFi.mode(WIFI_AP); WiFi.softAP(AP_NAME, AP_PASSWORD);
  static const char* headers[] = {"X-Trainer"}; web.collectHeaders(headers, 1);
  web.on("/", HTTP_GET, [] { web.send_P(200, "text/html", PAGE); });
  web.on("/history.csv", HTTP_GET, [] {
    if (!ours()) return;
    static History snapshot;
    portENTER_CRITICAL(&logLock); snapshot = history; portEXIT_CRITICAL(&logLock);
    String body; body.reserve(4096); body += Record::header();
    Record r; char line[192];
    for (unsigned i=0;i<History::capacity;++i) {
      if (snapshot.get(i,r)) { r.csv(line); body += line; }
    }
    web.sendHeader("Cache-Control","no-store");
    web.sendHeader("X-Storage-Error",storageError ? "1" : "0");
    web.send(200,"text/csv",body);
  });
  web.on("/reps", HTTP_GET, [] {
    if (!ours()) return;
    static RepStats snapshot[REP_COUNT];
    portENTER_CRITICAL(&lock);
    const unsigned id = latest.setId, count = latest.rowing ? 0 : latest.reps;
    memcpy(snapshot,recent,sizeof recent);
    portEXIT_CRITICAL(&lock);
    String body = String("{\"setId\":")+id+",\"reps\":[";
    const unsigned first = count > REP_COUNT ? count-REP_COUNT : 0;
    for (unsigned i=first;i<count;i++) {
      const auto& r = snapshot[i%REP_COUNT];
      char line[112];
      snprintf(line,sizeof line,"%s[%u,%.3f,%.3f,%.1f,%.1f,%.1f]",i==first?"":",",i+1,r.rangeM,r.speed,r.watts,r.loss,r.baseKg);
      body += line;
    }
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",body+"]}");
  });
  web.on("/status", HTTP_GET, sendStatus);
  web.on("/command", HTTP_POST, receiveCommand);
  web.begin();
  Serial.printf("Join Wi-Fi '%s' and open http://%s\n", AP_NAME, WiFi.softAPIP().toString().c_str());
}
void loop() { web.handleClient(); delay(2); }
