#include "lighting.h"
namespace {
bool brakeOn = false, leftOn = false, rightOn = false, hazardOn = false;
}
namespace Lighting {
void begin() {
  brakeOn = leftOn = rightOn = hazardOn = false;
  Serial.println("조명 GPIO 출력 비활성: LED 핀 설정 대기");
}
void update(bool brake, bool left, bool right, bool hazard) {
  // 핀 배치가 확정될 때까지 상태만 저장하고 물리 출력을 변경하지 않습니다.
  brakeOn = brake; leftOn = left; rightOn = right; hazardOn = hazard;
}
bool brakeActive() { return brakeOn; }
}
