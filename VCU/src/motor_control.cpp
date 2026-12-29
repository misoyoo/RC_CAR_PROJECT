#include "motor_control.h"
namespace {
// 드라이버 종류와 핀이 미정이므로 GPIO 출력을 설정하지 않습니다.
bool stopped = true;
}
namespace MotorControl {
void begin() { stopped = true; Serial.println("모터 출력 비활성: 드라이버/핀 설정 대기"); }
void stop() { stopped = true; }
void update(uint8_t throttlePercent, uint8_t brakePercent, char gear) {
  // 하드웨어가 확정되기 전에는 입력과 관계없이 안전 정지 상태를 유지합니다.
  (void)throttlePercent; (void)brakePercent; (void)gear; stopped = true;
}
bool isStopped() { return stopped; }
}
