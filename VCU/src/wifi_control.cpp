#include "wifi_control.h"
#include <WiFi.h>
#include <WebServer.h>

namespace {
constexpr char kApName[] = "RC-CAR-VCU";
constexpr char kApPassword[] = "rc-car-esp32";

WebServer server(80);
uint8_t throttle = 0;
uint8_t brake = 100;
char selectedGear = 'P';
bool left = false;
bool right = false;
bool hazard = false;
bool eStop = false;
uint32_t commandTime = 0;

uint8_t readPercent(const char* key, uint8_t fallback) {
  if (!server.hasArg(key)) return fallback;
  return static_cast<uint8_t>(constrain(server.arg(key).toInt(), 0, 100));
}

String optionHtml(char g) {
  String s = "<option value='";
  s += g;
  s += "'";
  if (selectedGear == g) s += " selected";
  s += ">";
  s += g;
  s += "</option>";
  return s;
}

void handleRoot() {
  commandTime = millis();
  String html;
  html.reserve(2400);
  html += "<!doctype html><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>RC Car VCU</title><style>body{font-family:sans-serif;max-width:420px;margin:16px auto;padding:0 12px;}";
  html += ".row{margin:10px 0;}button{padding:8px 12px;margin:2px;font-size:14px;}";
  html += ".estop{background:#dc2626;color:#fff;border:none;border-radius:6px;font-weight:bold;width:100%;padding:12px;}";
  html += ".ok{background:#16a34a;color:#fff;border:none;border-radius:6px;font-weight:bold;width:100%;padding:12px;}";
  html += ".hb{font-size:12px;color:#475569;}</style>";
  html += "<h2>RC Car VCU 조종</h2>";
  html += "<div class='hb'>연결 상태: <span id='hb'>확인 중...</span></div>";
  html += "<form id='ctrlForm' action='/cmd' method='GET'>";

  html += "<div class='row'><label>액셀 (<span id='tv'>";
  html += String(throttle);
  html += "</span>%)<br><input id='tInput' name='t' type='range' min='0' max='100' value='";
  html += String(throttle);
  html += "' oninput=\"document.getElementById('tv').textContent=this.value\" style='width:100%'></label><br>";
  html += "<button type='button' onclick='setT(0)'>0%</button>"
          "<button type='button' onclick='setT(25)'>25%</button>"
          "<button type='button' onclick='setT(50)'>50%</button>"
          "<button type='button' onclick='setT(75)'>75%</button>"
          "<button type='button' onclick='setT(100)'>100%</button></div>";

  html += "<div class='row'><label>브레이크 (<span id='bv'>";
  html += String(brake);
  html += "</span>%)<br><input id='bInput' name='b' type='range' min='0' max='100' value='";
  html += String(brake);
  html += "' oninput=\"document.getElementById('bv').textContent=this.value\" style='width:100%'></label><br>";
  html += "<button type='button' onclick='setB(0)'>0%</button>"
          "<button type='button' onclick='setB(25)'>25%</button>"
          "<button type='button' onclick='setB(50)'>50%</button>"
          "<button type='button' onclick='setB(75)'>75%</button>"
          "<button type='button' onclick='setB(100)'>100%</button></div>";

  html += "<div class='row'><label>기어 <select name='g'>";
  html += optionHtml('P') + optionHtml('R') + optionHtml('N') + optionHtml('D');
  html += "</select></label></div>";

  html += "<div class='row'>";
  html += String("<label><input type='checkbox' name='l'") + (left ? " checked" : "") + ">좌측</label> ";
  html += String("<label><input type='checkbox' name='r'") + (right ? " checked" : "") + ">우측</label> ";
  html += String("<label><input type='checkbox' name='h'") + (hazard ? " checked" : "") + ">비상등</label></div>";

  html += String("<input type='hidden' id='eInput' name='e' value='") + (eStop ? "1" : "0") + "'>";
  html += "<div class='row'><button type='submit' class='ok'>명령 전송</button></div>";
  html += "<div class='row'><button type='button' class='estop' onclick='toggleE()'>";
  html += eStop ? "비상 정지 해제 (현재 정지 중)" : "비상 정지 (E-STOP)";
  html += "</button></div></form>";

  html += "<script>"
          "function setT(v){document.getElementById('tInput').value=v;document.getElementById('tv').textContent=v;document.getElementById('ctrlForm').submit();}"
          "function setB(v){document.getElementById('bInput').value=v;document.getElementById('bv').textContent=v;document.getElementById('ctrlForm').submit();}"
          "function toggleE(){var el=document.getElementById('eInput');el.value=(el.value==='1'?'0':'1');document.getElementById('ctrlForm').submit();}"
          "function ping(){fetch('/ping',{cache:'no-store'}).then(function(r){document.getElementById('hb').textContent=r.ok?'정상 연결':'응답 오류';})"
          ".catch(function(){document.getElementById('hb').textContent='연결 끊김 (안전 정지)';});}"
          "ping();setInterval(ping,400);"
          "</script>";
  server.send(200, "text/html; charset=utf-8", html);
}

void handlePing() {
  commandTime = millis();
  server.send(200, "text/plain", "OK");
}

void handleCommand() {
  throttle = readPercent("t", 0);
  brake = readPercent("b", 0);
  if (server.hasArg("g")) {
    const String value = server.arg("g");
    if (value.length() == 1 && String("PRND").indexOf(value[0]) >= 0) {
      selectedGear = value[0];
    }
  }
  left = server.hasArg("l");
  right = server.hasArg("r");
  hazard = server.hasArg("h");
  if (server.hasArg("e")) {
    eStop = (server.arg("e") == "1");
  }
  if (eStop) {
    throttle = 0;
    brake = 100;
    selectedGear = 'P';
  }
  commandTime = millis();
  Serial.printf("조종 명령: 액셀=%u%% 브레이크=%u%% 기어=%c 좌=%u 우=%u 비상=%u E-STOP=%u\n",
      throttle, brake, selectedGear, left, right, hazard, eStop);

  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "OK");
}
}  // namespace

namespace WifiControl {
void begin() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(kApName, kApPassword)) Serial.println("Wi-Fi AP 시작 실패");
  server.on("/", HTTP_GET, handleRoot);
  server.on("/cmd", HTTP_GET, handleCommand);
  server.on("/ping", HTTP_GET, handlePing);
  server.begin();
  Serial.printf("Wi-Fi AP: %s / IP: %s\n", kApName, WiFi.softAPIP().toString().c_str());
}

void update() { server.handleClient(); }
bool isClientConnected() { return WiFi.softAPgetStationNum() > 0; }
uint32_t lastCommandMillis() { return commandTime; }
uint8_t throttlePercent() { return throttle; }
uint8_t brakePercent() { return brake; }
char gear() { return selectedGear; }
bool leftSignal() { return left; }
bool rightSignal() { return right; }
bool hazardSignal() { return hazard; }
bool emergencyStop() { return eStop; }
}  // namespace WifiControl
