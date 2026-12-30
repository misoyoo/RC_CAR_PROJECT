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

bool hasLoggedCommand = false;
uint8_t lastLogThrottle = 255;
uint8_t lastLogBrake = 255;
char lastLogGear = 0;
uint8_t lastLogFlags = 255;

const char kPage[] PROGMEM = R"HTML(
<!doctype html><html lang="ko"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#10151d"><title>RC CAR · VCU</title>
<style>
:root{color-scheme:dark;--bg:#0b1017;--card:#151d28;--line:#263241;--muted:#9caabc;--text:#f4f7fb;--blue:#48a7ff;--red:#ff6574;--green:#62e2ae;--amber:#fbbf24}
*{box-sizing:border-box}
body{margin:0;background:radial-gradient(ellipse at 50% -15%,#24374d 0,#101720 38%,var(--bg) 75%);font:16px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;color:var(--text);min-height:100vh;padding:18px 14px 32px}
.app{max-width:620px;margin:0 auto}
.top{display:flex;align-items:center;justify-content:space-between;margin:4px 2px 18px}
.brand{display:flex;align-items:center;gap:12px}
.mark{width:42px;height:42px;border-radius:14px;background:linear-gradient(145deg,#46b7ff,#5967f5);display:grid;place-items:center;font-size:20px;font-weight:800;box-shadow:0 8px 24px #347cff33}
.eyebrow{font-size:11px;letter-spacing:.18em;color:#9fb2c9;font-weight:700}
.title{font-size:20px;font-weight:800;letter-spacing:.02em}
.connection{display:flex;align-items:center;gap:8px;color:var(--muted);font-size:12px}
.dot{width:8px;height:8px;background:var(--green);border-radius:50%;box-shadow:0 0 12px #62e2ae99}
.dot.offline{background:var(--red);box-shadow:0 0 12px #ff657499}
.card{background:linear-gradient(150deg,#192330,#131a24);border:1px solid var(--line);border-radius:20px;padding:18px;margin-bottom:14px;box-shadow:0 14px 38px #0002}
.section-title{display:flex;justify-content:space-between;align-items:center;margin:0 0 14px}
.section-title h2{font-size:14px;letter-spacing:.08em;margin:0;color:#c6d1df}
.section-title span{font-size:11px;color:#8292a5}
.pedals{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.pedal{padding:14px 12px;border-radius:16px;background:#0e151e;border:1px solid #243140}
.pedal-head{display:flex;justify-content:space-between;align-items:center;margin-bottom:8px}
.pedal-name{font-size:14px;font-weight:700}
.value{font-variant-numeric:tabular-nums;font-size:28px;font-weight:800;letter-spacing:-.04em;margin:2px 0 8px}
.value small{font-size:14px;color:#aab8c9;margin-left:2px}
.pedal.accel .value{color:var(--blue)}
.pedal.brake .value{color:var(--red)}
input[type=range]{appearance:none;width:100%;height:9px;border-radius:99px;outline:0;margin:8px 0 4px;background:linear-gradient(90deg,var(--accent) 0%,var(--accent) var(--pct),#303b49 var(--pct),#303b49 100%);touch-action:pan-y}
input[type=range]::-webkit-slider-thumb{appearance:none;width:24px;height:24px;border-radius:50%;background:#fff;border:4px solid var(--accent);box-shadow:0 3px 12px #0008}
input[type=range]::-moz-range-thumb{width:18px;height:18px;border-radius:50%;background:#fff;border:4px solid var(--accent);box-shadow:0 3px 12px #0008}
.presets{display:grid;grid-template-columns:repeat(5,1fr);gap:4px;margin-top:8px}
.preset{padding:6px 0;border-radius:8px;border:1px solid #2b3949;background:#131c28;color:#b8c7d9;font-size:11px;font-weight:700;cursor:pointer}
.preset:active{transform:scale(.95)}
.preset.active{background:var(--accent);border-color:var(--accent);color:#081018}
.gear-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:9px}
.gear{height:52px;border:1px solid #344254;border-radius:14px;background:#101721;color:#bdc9d8;font-size:18px;font-weight:800;cursor:pointer;transition:transform .12s,border-color .12s,background .12s}
.gear:active,.toggle:active,.estop:active{transform:scale(.97)}
.gear.active{background:linear-gradient(145deg,#247ce8,#4565ed);color:#fff;border-color:#5fa8ff;box-shadow:0 8px 20px #3078ee35}
.gear[data-gear="R"].active{background:linear-gradient(145deg,#df4557,#f06c70);border-color:#ff8891;box-shadow:0 8px 20px #df455735}
.toggles{display:grid;grid-template-columns:repeat(3,1fr);gap:9px}
.toggle{min-height:48px;border-radius:14px;border:1px solid #344254;background:#101721;color:#bfccda;font-size:13px;font-weight:700;cursor:pointer;transition:.12s}
.toggle.active{color:#fff;background:#1b5d51;border-color:#4dd4aa}
.toggle[data-toggle="h"].active{background:#92400e;border-color:var(--amber)}
.estop{width:100%;min-height:54px;border-radius:15px;border:2px solid #f87171;background:linear-gradient(145deg,#dc2626,#b91c1c);color:#fff;font-size:16px;font-weight:800;letter-spacing:.03em;cursor:pointer;box-shadow:0 8px 22px #dc262644}
.estop.active{background:linear-gradient(145deg,#7f1d1d,#450a0a);border-color:#fca5a5}
.hint{margin:12px 2px 0;color:#91a0b2;font-size:11px;line-height:1.5}
.hint b{color:#c4d2e1}
.foot{margin:14px 5px 0;text-align:center;color:#6f8094;font-size:11px}
.pill{display:inline-flex;align-items:center;gap:6px;border:1px solid #283747;border-radius:99px;padding:6px 12px;color:#afbed0;font-size:11px}
.small-dot{width:6px;height:6px;border-radius:50%;background:var(--green)}
@media(max-width:440px){body{padding:12px 10px}.card{padding:14px}.pedals{grid-template-columns:1fr}.value{font-size:26px}}
</style></head><body><main class="app">
<header class="top">
  <div class="brand"><div class="mark">RC</div><div><div class="eyebrow">RC CAR ECU</div><div class="title">VCU Control</div></div></div>
  <div class="connection"><i id="connDot" class="dot"></i><span id="connText">연결 확인 중...</span></div>
</header>

<section class="card">
  <div class="section-title"><h2>페달 입력</h2><span>조작 시 즉시 전송 (0~100%)</span></div>
  <div class="pedals">
    <div class="pedal accel" style="--accent:var(--blue)">
      <div class="pedal-head"><span class="pedal-name">액셀</span><span>⚡</span></div>
      <div class="value"><span id="av">0</span><small>%</small></div>
      <input id="a" type="range" min="0" max="100" value="0" aria-label="액셀">
      <div class="presets">
        <button class="preset" data-target="a" data-val="0">0</button>
        <button class="preset" data-target="a" data-val="25">25</button>
        <button class="preset" data-target="a" data-val="50">50</button>
        <button class="preset" data-target="a" data-val="75">75</button>
        <button class="preset" data-target="a" data-val="100">100</button>
      </div>
    </div>
    <div class="pedal brake" style="--accent:var(--red)">
      <div class="pedal-head"><span class="pedal-name">브레이크</span><span>◉</span></div>
      <div class="value"><span id="bv">100</span><small>%</small></div>
      <input id="b" type="range" min="0" max="100" value="100" aria-label="브레이크">
      <div class="presets">
        <button class="preset" data-target="b" data-val="0">0</button>
        <button class="preset" data-target="b" data-val="25">25</button>
        <button class="preset" data-target="b" data-val="50">50</button>
        <button class="preset" data-target="b" data-val="75">75</button>
        <button class="preset" data-target="b" data-val="100">100</button>
      </div>
    </div>
  </div>
</section>

<section class="card">
  <div class="section-title"><h2>기어 선택</h2><span id="gearHint">P · 주차</span></div>
  <div class="gear-grid">
    <button class="gear active" data-gear="P">P</button>
    <button class="gear" data-gear="R">R</button>
    <button class="gear" data-gear="N">N</button>
    <button class="gear" data-gear="D">D</button>
  </div>
</section>

<section class="card">
  <div class="section-title"><h2>방향지시등 및 비상등</h2><span>비상등 우선 점멸</span></div>
  <div class="toggles">
    <button class="toggle" data-toggle="l">◀ 좌측</button>
    <button class="toggle" data-toggle="r">우측 ▶</button>
    <button class="toggle" data-toggle="h">⚠ 비상등</button>
  </div>
</section>

<section class="card">
  <button id="estopBtn" class="estop">비상 정지 (E-STOP)</button>
  <p class="hint"><b>안전 로직:</b> 브레이크 우선 · R↔D 정지 후 전환 · 2.5초 무응답 시 자동 정지(P / 브레이크 100%)</p>
</section>

<div class="foot"><span class="pill"><i class="small-dot"></i> VCU 로컬 AP · 192.168.4.1</span></div>
</main>

<script>
const state={a:0,b:100,g:'P',l:false,r:false,h:false,e:false};
let dirty=false,sending=false;
const gearLabel={P:'P · 주차',R:'R · 후진',N:'N · 중립',D:'D · 전진'};

function setConn(ok){
  document.getElementById('connDot').classList.toggle('offline',!ok);
  document.getElementById('connText').textContent=ok?'직접 연결됨':'연결 끊김 · 안전 정지';
}

function draw(){
  for(const key of ['a','b']){
    const input=document.getElementById(key);
    input.value=state[key];
    document.getElementById(key+'v').textContent=state[key];
    input.style.setProperty('--pct',state[key]+'%');
  }
  document.querySelectorAll('.preset').forEach(btn=>{
    btn.classList.toggle('active',state[btn.dataset.target]===Number(btn.dataset.val));
  });
  document.querySelectorAll('.gear').forEach(x=>x.classList.toggle('active',x.dataset.gear===state.g));
  document.getElementById('gearHint').textContent=gearLabel[state.g]||'P · 주차';
  document.querySelectorAll('.toggle').forEach(x=>x.classList.toggle('active',state[x.dataset.toggle]));
  const eb=document.getElementById('estopBtn');
  eb.classList.toggle('active',state.e);
  eb.textContent=state.e?'비상 정지 해제 (현재 E-STOP 작동 중)':'비상 정지 (E-STOP)';
}

async function fetchWithTimeout(url){
  const ctrl=typeof AbortController!=='undefined'?new AbortController():null;
  const timer=ctrl?setTimeout(()=>ctrl.abort(),800):null;
  try{
    const res=await fetch(url,ctrl?{cache:'no-store',signal:ctrl.signal}:{cache:'no-store'});
    setConn(res.ok);
    return res;
  }catch(err){
    setConn(false);
    return null;
  }finally{
    if(timer)clearTimeout(timer);
  }
}

async function flush(){
  if(sending)return;
  sending=true;
  while(dirty){
    dirty=false;
    const q=new URLSearchParams({a:state.a,b:state.b,g:state.g,e:state.e?'1':'0'});
    for(const k of ['l','r','h'])if(state[k])q.set(k,'1');
    await fetchWithTimeout('/cmd?'+q.toString());
  }
  sending=false;
}

async function heartbeat(){
  if(sending)return;
  if(dirty){flush();return;}
  sending=true;
  await fetchWithTimeout('/ping');
  sending=false;
}

function changed(){draw();dirty=true;flush();}

for(const key of ['a','b']){
  document.getElementById(key).addEventListener('input',ev=>{
    state[key]=Number(ev.target.value);
    changed();
  });
}
document.querySelectorAll('.preset').forEach(btn=>{
  btn.addEventListener('click',()=>{
    state[btn.dataset.target]=Number(btn.dataset.val);
    changed();
  });
});
document.querySelectorAll('.gear').forEach(btn=>{
  btn.addEventListener('click',()=>{
    state.g=btn.dataset.gear;
    changed();
  });
});
document.querySelectorAll('.toggle').forEach(btn=>{
  btn.addEventListener('click',()=>{
    const k=btn.dataset.toggle;
    state[k]=!state[k];
    if(k==='h'&&state.h){state.l=false;state.r=false;}
    if((k==='l'||k==='r')&&state[k])state.h=false;
    changed();
  });
});
document.getElementById('estopBtn').addEventListener('click',()=>{
  state.e=!state.e;
  if(state.e){state.a=0;state.b=100;state.g='P';state.l=false;state.r=false;state.h=true;}
  changed();
});

let hbTimer=null;
function startHeartbeat(){
  if(!hbTimer)hbTimer=setInterval(heartbeat,350);
}

draw();
fetchWithTimeout('/status').then(r=>r&&r.ok?r.json():null).then(d=>{
  if(d){
    if(typeof d.throttle==='number')state.a=d.throttle;
    if(typeof d.brake==='number')state.b=d.brake;
    if(typeof d.gear==='string'&&d.gear.length===1)state.g=d.gear;
    if(typeof d.left==='boolean')state.l=d.left;
    if(typeof d.right==='boolean')state.r=d.right;
    if(typeof d.hazard==='boolean')state.h=d.hazard;
    if(typeof d.estop==='boolean')state.e=d.estop;
    draw();
  }
}).catch(()=>{}).finally(startHeartbeat);
</script></body></html>
)HTML";

uint8_t readPercent(const char* key, uint8_t fallback) {
  if (!server.hasArg(key)) return fallback;
  return static_cast<uint8_t>(constrain(server.arg(key).toInt(), 0, 100));
}

void handleRoot() {
  commandTime = millis();
  server.sendHeader("Connection", "close");
  server.send_P(200, "text/html; charset=utf-8", kPage);
}

void handlePing() {
  commandTime = millis();
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", "OK");
}

void handleCommand() {
  // 새 파라미터(a)와 기존 호환 파라미터(t) 모두 허용합니다.
  if (server.hasArg("a")) throttle = readPercent("a", throttle);
  else if (server.hasArg("t")) throttle = readPercent("t", throttle);
  brake = readPercent("b", brake);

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

  // 350ms heartbeat로 시리얼이 도배되지 않도록 값이 바뀔 때만 로그를 출력합니다.
  const uint8_t flags = (left ? 0x01 : 0) | (right ? 0x02 : 0) |
                        (hazard ? 0x04 : 0) | (eStop ? 0x08 : 0);
  if (!hasLoggedCommand || throttle != lastLogThrottle || brake != lastLogBrake ||
      selectedGear != lastLogGear || flags != lastLogFlags) {
    hasLoggedCommand = true;
    lastLogThrottle = throttle;
    lastLogBrake = brake;
    lastLogGear = selectedGear;
    lastLogFlags = flags;
    Serial.printf("웹 명령: 액셀=%u%% 브레이크=%u%% 기어=%c 좌=%u 우=%u 비상=%u E-STOP=%u\n",
        throttle, brake, selectedGear, left, right, hazard, eStop);
  }
  server.sendHeader("Connection", "close");
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleStatus() {
  String json = "{\"throttle\":";
  json += String(throttle);
  json += ",\"brake\":";
  json += String(brake);
  json += ",\"gear\":\"";
  json += selectedGear;
  json += "\",\"left\":";
  json += left ? "true" : "false";
  json += ",\"right\":";
  json += right ? "true" : "false";
  json += ",\"hazard\":";
  json += hazard ? "true" : "false";
  json += ",\"estop\":";
  json += eStop ? "true" : "false";
  json += "}";
  server.sendHeader("Connection", "close");
  server.send(200, "application/json", json);
}

void handleNotFound() {
  server.sendHeader("Connection", "close");
  server.send(404, "text/plain", "Not Found");
}
}  // namespace

namespace WifiControl {
void begin() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(kApName, kApPassword)) Serial.println("Wi-Fi AP 시작 실패");
  server.on("/", HTTP_GET, handleRoot);
  server.on("/cmd", HTTP_GET, handleCommand);
  server.on("/ping", HTTP_GET, handlePing);
  server.on("/status", HTTP_GET, handleStatus);
  server.onNotFound(handleNotFound);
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
