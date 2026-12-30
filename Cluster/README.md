# Cluster (`LILYGO T-Display-S3 / ESP32-S3R8`)

LILYGO T-Display-S3 (`ESP32-S3R8`, 내장 1.9" ST7789 8-bit 병렬 LCD)용 독립 PlatformIO 프로젝트입니다.

## 빌드 환경

| 환경 | 명령 예시 | 용도 |
| --- | --- | --- |
| `lilygo-t-displays3` *(기본)* | `pio run -e lilygo-t-displays3 -t upload` | CAN `0x100`/`0x101` 수신 + ST7789 LCD 계기판 표시 |
| `twai_loopback` | `pio run -e twai_loopback -t upload` | 트랜시버 없이 TWAI 자체 수신 요청(`0x7A0`, `[0x5A, cnt]`) 시험 |
| `safe_no_can` | `pio run -e safe_no_can -t upload` | CAN 없이 ST7789 LCD 화면·부팅 단독 확인 |

## 확정 핀맵

- **CAN (SN65HVD230, 3.3V, 120Ω 유지 - 버스 우측 끝단)**:
  - `CAN_TX = GPIO 1` → 트랜시버 `CTX`
  - `CAN_RX = GPIO 2` → 트랜시버 `CRX`
- **내장 LCD (`Arduino_GFX` 8-bit 병렬, 외부 연결 금지)**:
  - 데이터/제어: `DC=7, CS=6, WR=8, RD=9, RST=5, D0~D7=39,40,41,42,45,46,47,48`
  - 전원/백라이트: `GPIO 15 = HIGH` (배터리/외부 5V 구동용), `GPIO 38 = HIGH`

## 동작 요약

- `moononournation/GFX Library for Arduino@1.4.9`로 가로 `320×170` 화면에 속도(`km/h`), 좌/우 RPM(`int16`), 기어(`P/R/N/D`), 상단 CAN 상태(`CAN OK` / `CAN ERR`)를 부분 갱신으로 표시합니다.
- `1000 ms` 이상 CAN 메시지가 수신되지 않으면 `CAN ERR` 배지와 시리얼 경고를 출력하며, `BUS_OFF` 감지 시 자동 복구를 시도합니다.
