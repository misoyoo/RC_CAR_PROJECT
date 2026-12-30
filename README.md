# RC_CAR_PROJECT

ESP32-WROOM-32D 3개(VCU, BCM, Logger)와 LILYGO T-Display-S3(`ESP32-S3R8`) 1개(Cluster)로 구성하는 소형 RC카 ECU 및 CAN 통신 프로젝트입니다. 각 ECU 폴더는 독립된 PlatformIO 프로젝트입니다.

## 하드웨어 구성

| 노드 | 보드 모델 | 주요 역할 | CAN 핀 (`TX / RX`) | 종단 저항 (120Ω) |
| --- | --- | --- | --- | --- |
| **VCU** | ESP32-WROOM-32D | Wi-Fi AP 웹 조종, 안전 제어, MDD10A 모터·엔코더, CAN 송신 | `GPIO 21 / 22` | 유지 (버스 좌측 끝단) |
| **BCM** | ESP32-WROOM-32D | CAN `0x102` 수신, 브레이크/방향지시등/비상등 LED 제어 | `GPIO 21 / 22` | **제거** (중간 노드) |
| **Cluster** | LILYGO T-Display-S3 (`ESP32-S3R8`) | CAN `0x100`/`0x101` 수신, 1.9" ST7789 LCD 계기판 표시 | `GPIO 1 / 2` | 유지 (버스 우측 끝단) |
| **Logger** | ESP32-WROOM-32D | CAN 로깅, NOR Flash(W25Qxx) vs FRAM(MB85RSxx) 성능·소비전력 비교 | `GPIO 21 / 22` | **제거** (4노드 연결 시) |

## 현재 상태

- **VCU / BCM**: 확정 핀맵과 안전 로직(브레이크 우선, `R↔D` 정지 후 방향 변경, Wi-Fi/CAN 타임아웃, 비상 정지, 0/25/50/75/100% 테스트 UI, BCM 점멸/비상등 우선)을 반영했습니다.
  - VCU 기본 빌드(`esp32dev`)는 **CAN·엔코더 활성화 + 모터 출력 비활성화(안전)** 상태이며, 실제 주행 출력은 `drive` 환경을 선택합니다.
  - BCM 기본 빌드(`esp32dev`)는 **CAN + LED GPIO 출력 활성화** 상태입니다.
  - CAN 없이 단독 테스트할 때는 `safe_no_can`, 트랜시버 없이 컨트롤러 자가 시험할 때는 `twai_loopback` 환경을 사용합니다.
- **Cluster**: T-Display-S3 (`GPIO 1/2` CAN, `GPIO 15` LCD 전원 활성화)에서 **`Arduino_GFX` 기반 1.9" ST7789 LCD 계기판**(속도, 좌/우 RPM, 기어, CAN 상태 배지)과 시리얼 출력을 함께 지원합니다.
- **Logger**: 핀맵 및 10Ω 션트 오실로스코프 측정 가이드를 정리했습니다.

## 참고 문서

- CAN 메시지 사양: [docs/CAN_Message_Specification.md](docs/CAN_Message_Specification.md)
- ECU 기능 및 안전 원칙: [docs/ECU_Functions.md](docs/ECU_Functions.md)
- 노드별 확정 핀맵 및 배선 체크리스트: [docs/Pinmap_Specification.md](docs/Pinmap_Specification.md)
- 브레드보드 대화형 배선 회로도: [docs/RC_CAR_Breadboard_Wiring.html](docs/RC_CAR_Breadboard_Wiring.html)
