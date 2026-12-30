# BCM (`ESP32-WROOM-32D`)

ESP32-WROOM-32D용 독립 PlatformIO 프로젝트입니다.

## 빌드 환경

| 환경 | 명령 예시 | 용도 |
| --- | --- | --- |
| `esp32dev` *(기본)* | `pio run -e esp32dev -t upload` | CAN `0x102` 수신 및 브레이크/방향지시등 LED 제어 |
| `twai_loopback` | `pio run -e twai_loopback -t upload` | 트랜시버 없이 TWAI 자체 수신 요청(`0x7A0`, `[0x5A, cnt]`) 시험 |
| `safe_no_can` | `pio run -e safe_no_can -t upload` | CAN 없이 부팅 및 LED 초기화 확인 |

## 확정 핀맵

- **CAN (SN65HVD230, 3.3V, 120Ω 제거 완료)**: `CAN_TX = GPIO 21` → `CTX`, `CAN_RX = GPIO 22` → `CRX`
- **LED 출력 (`220~330Ω` 직렬 저항 필수)**:
  - 브레이크등: `GPIO 25`
  - 좌측 방향지시등: `GPIO 26`
  - 우측 방향지시등: `GPIO 27`

## 동작 요약

- CAN `0x102` (DLC 1)의 비트 0(브레이크), 1(좌), 2(우), 3(비상등)을 수신해 LED를 제어합니다.
- **비상등 우선**: 비상등 비트가 `1`이면 좌/우 개별 입력보다 우선해 양쪽 방향지시등을 `500 ms` 주기로 동시 점멸합니다.
- **CAN 타임아웃 처리**: `1000 ms` 이상 `0x102`가 수신되지 않으면 시리얼에 CAN 통신 끊김 오류를 출력하고 모든 LED를 소등(안전 상태)합니다.
