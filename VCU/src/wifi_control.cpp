#include "wifi_control.h"
#include <WiFi.h>
#include <WebServer.h>

namespace {
// AP 설정은 필요하면 여기서 변경합니다.
constexpr char kApName[] = "RC-CAR-VCU";
constexpr char kApPassword[] = "rc-car-esp32";
WebServer server(80);
uint8_t throttle = 0, brake = 0;
char selectedGear = 'P';
bool left = false, right = false, hazard = false;
uint32_t commandTime = 0;

uint8_t readPercent(const char* key) {
  if (!server.hasArg(key)) return 0;
  return static_cast<uint8_t>(constrain(server.arg(key).toInt(), 0, 100));
}
void handleRoot() {
  server.send(200, "text/html; charset=utf-8",
      "<!doctype html><meta name='viewport' content='width=device-width'>"
      "<title>RC Car VCU</title><h2>RC Car VCU</h2>"
      "<form action='/cmd'><label>Accel <input name='t' type='range' min='0' max='100'></label><br>"
      "<label>Brake <input name='b' type='range' min='0' max='100'></label><br>"
      "<label>Gear <select name='g'><option>P</option><option>R</option><option>N</option><option>D</option></select></label><br>"
      "<label><input type='checkbox' name='l'>Left</label><label><input type='checkbox' name='r'>Right</label>"
      "<label><input type='checkbox' name='h'>Hazard</label><button>Send</button></form>");
}
void handleCommand() {
  throttle = readPercent("t"); brake = readPercent("b");
  if (server.hasArg("g")) {
    const String value = server.arg("g");
    if (value.length() == 1 && String("PRND").indexOf(value[0]) >= 0) selectedGear = value[0];
  }
  left = server.hasArg("l"); right = server.hasArg("r"); hazard = server.hasArg("h");
  commandTime = millis();
  Serial.printf("조종 명령 수신: 액셀=%u%% 브레이크=%u%% 기어=%c 좌=%u 우=%u 비상=%u\n",
      throttle, brake, selectedGear, left, right, hazard);
  String response = "<!doctype html><meta name='viewport' content='width=device-width'>";
  response += "<meta charset='utf-8'><title>VCU 명령 확인</title><h2>명령 수신 완료</h2><p>액셀: ";
  response += String(throttle); response += "%</p><p>브레이크: ";
  response += String(brake); response += "%</p><p>기어: ";
  response += selectedGear; response += "</p><p>좌측 방향지시등: ";
  response += left ? "켜짐" : "꺼짐"; response += "</p><p>우측 방향지시등: ";
  response += right ? "켜짐" : "꺼짐"; response += "</p><p>비상등: ";
  response += hazard ? "켜짐" : "꺼짐";
  response += "</p><a href='/'>조종 화면으로 돌아가기</a>";
  server.send(200, "text/html; charset=utf-8", response);
}
}

namespace WifiControl {
void begin() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(kApName, kApPassword)) Serial.println("Wi-Fi AP 시작 실패");
  server.on("/", HTTP_GET, handleRoot); server.on("/cmd", HTTP_GET, handleCommand);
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
}
