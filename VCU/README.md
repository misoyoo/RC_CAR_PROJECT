# VCU (`ESP32-WROOM-32D`)

ESP32-WROOM-32D용 독립 PlatformIO 프로젝트입니다.

## 빌드 환경

| 환경 | 명령 예시 | 용도 |
| --- | --- | --- |
| `esp32dev` *(기본)* | `pio run -e esp32dev -t upload` | 브레드보드 CAN/웹/엔코더 시험 (**모터 출력 비활성**) |
| `drive` | `pio run -e drive -t upload` | MDD10A 모터 PWM/DIR 출력 포함 실제 주행 시험 |
| `twai_loopback` | `pio run -e twai_loopback -t upload` | 트랜시버 없이 TWAI 자체 수신 요청(`0x7A0`, `[0x5A, cnt]`) 시험 |
| `safe_no_can` | `pio run -e safe_no_can -t upload` | CAN/모터 없이 Wi-Fi AP 웹 화면만 단독 시험 |

## 확정 핀맵

- **CAN (SN65HVD230, 3.3V, 120Ω 유지)**: `CAN_TX = GPIO 21` → `CTX`, `CAN_RX = GPIO 22` → `CRX`
- **모터 드라이버 (MDD10A)**: `DIR1 = 16`, `PWM1 = 17`, `DIR2 = 18`, `PWM2 = 19`
- **엔코더**: 좌 `A=25, B=26` / 우 `A=32, B=33` *(5V 출력 엔코더는 `1kΩ/2kΩ` 분압 필수, 분압 시 `RC_ENCODER_USE_PULLUP=0` 권장)*

## 실행 흐름 및 안전 로직

- SoftAP `RC-CAR-VCU` (암호 `rc-car-esp32`) 연결 후 `http://192.168.4.1`에서 조종합니다.
  - 다크 테마 실시간 웹 UI로 슬라이더·버튼 조작 시 새로고침 없이 즉시 전송되며(`350 ms` 자동 heartbeat), 액셀·브레이크 `0 / 25 / 50 / 75 / 100%` 빠른 테스트 버튼과 비상 정지(E-STOP) 버튼을 제공합니다.
- **안전 규칙**:
  - Wi-Fi 미연결 또는 `1000 ms` 명령 미수신 시 즉시 모터 정지, 기어 `P`, 브레이크 `100%`
  - 비상 정지(E-Stop) 시 모터 정지, 기어 `P`, 브레이크 `100%`, 비상등 점등
  - 액셀·브레이크 동시 입력 시 **브레이크 우선**
  - `P`/`N` 기어에서는 구동 금지
  - `R ↔ D` 전환 시 정지(RPM 0 + `300 ms` 유지) 확인 후 방향 변경
- **CAN 송신**: `0x100`(속도/좌우 RPM, 100 ms), `0x101`(기어, 100 ms), `0x102`(브레이크/조명, 상태 변경 시 즉시 + 100 ms).
- 엔코더의 실제 `PPR`(출력축 기준)과 휠 둘레(`kWheelCircumferenceM`)는 [src/encoder.cpp](src/encoder.cpp) 상단 상수를 실제 모터 사양에 맞게 조정하세요.
