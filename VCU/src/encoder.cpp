#include "encoder.h"
namespace Encoder {
void begin() { Serial.println("엔코더 입력 비활성: 핀/PPR/휠 치수 설정 대기"); }
void update() { /* 엔코더 사양과 핀이 확정된 뒤 펄스 측정을 추가합니다. */ }
int16_t leftRpm() { return 0; }
int16_t rightRpm() { return 0; }
float vehicleSpeedKmh() { return 0.0f; }
}
