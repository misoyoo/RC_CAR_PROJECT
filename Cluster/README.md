# Cluster (`LILYGO T-Display-S3 / ESP32-S3R8`)

LILYGO T-Display-S3 (`ESP32-S3R8`, 내장 1.9" ST7789 8-bit 병렬 LCD)용 독립 PlatformIO 프로젝트입니다.

## 빌드 환경

| 환경 | 명령 예시 | 용도 |
| --- | --- | --- |
| `lilygo-t-displays3` *(기본)* | `pio run -e lilygo-t-displays3 -t upload` | CAN `0x100`/`0x101` 수신 및 시리얼/화면 출력 |
| `twai_loopback` | `pio run -e twai_loopback -t upload` | 트랜시버 없이 TWAI 자체 수신 요청(`0x7A0`, `[0x5A, cnt]`) 시험 |
| `safe_no_can` | `pio run -e safe_no_can -t upload` | CAN 없이 보드 부팅/시리얼 확인 |

## 확정 핀맵

- **CAN (SN65HVD230, 3.3V, 120Ω 유지 - 버스 우측 끝단)**:
  - `CAN_TX = GPIO 1` → 트랜시버 `CTX`
  - `CAN_RX = GPIO 2` → 트랜시버 `CRX`
- **내장 LCD (외부 연결 금지)**: `GPIO 5~9, 15, 38~42, 45~48`
  - 배터리/외부 5V 구동 시 LCD 전원을 켜기 위해 부팅 시 `GPIO 15`를 `HIGH`로 설정합니다.

## 동작 및 향후 LCD 연동

- CAN ID `0x100`(속도, 좌/우 RPM)과 `0x101`(기어 `P/R/N/D`)을 수신해 디코딩합니다.
- `1000 ms` 이상 메시지가 수신되지 않으면 **CAN 통신 이상** 상태를 보고합니다.
- 현재 [src/display.cpp](src/display.cpp)는 시리얼 출력 기반 골격이며, `TFT_eSPI` (`Setup206_LilyGo_T_Display_S3.h`) 라이브러리를 추가해 `Display::render(...)` 내부에 계기판 UI를 그리면 바로 화면에 표시됩니다.
