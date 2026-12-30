# RC카 프로젝트 확정 핀맵 및 배선 사양

대화형 브레드보드 배선 회로도는 [RC_CAR_Breadboard_Wiring.html](RC_CAR_Breadboard_Wiring.html)을 참고하세요.

## 1. 노드별 하드웨어 모델

| 노드 | 보드 모델 | CAN 120Ω 종단 저항 |
| --- | --- | --- |
| **VCU** | ESP32-WROOM-32D | 유지 (버스 좌측 끝단) |
| **BCM** | ESP32-WROOM-32D | **제거** (중간 노드) |
| **Logger** | ESP32-WROOM-32D | **제거** (4노드 연결 시 중간 노드) |
| **Cluster** | LILYGO T-Display-S3 (`ESP32-S3R8`) | 유지 (버스 우측 끝단) |

## 2. 노드별 통합 핀맵

| 노드 | 보드 모델 | 기능 | 연결 부품 | 신호명 | GPIO | 레벨 | 비고 및 배선 주의사항 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| VCU / BCM / Logger | ESP32-WROOM-32D | CAN 송신 | SN65HVD230 | `CAN_TX` | `GPIO 21` | 3.3V | 트랜시버 `CTX/TX` 직결 (교차 금지) |
| VCU / BCM / Logger | ESP32-WROOM-32D | CAN 수신 | SN65HVD230 | `CAN_RX` | `GPIO 22` | 3.3V | 트랜시버 `CRX/RX` 직결 (교차 금지) |
| Cluster | T-Display-S3 (`ESP32-S3R8`) | CAN 송신 | SN65HVD230 | `CAN_TX` | `GPIO 1` | 3.3V | ESP32-S3에는 GPIO 22 없음 (좌측 헤더) |
| Cluster | T-Display-S3 (`ESP32-S3R8`) | CAN 수신 | SN65HVD230 | `CAN_RX` | `GPIO 2` | 3.3V | 좌측 헤더, USB 시리얼과 충돌 없음 |
| 전체 노드 | 공통 | CAN 전원 | SN65HVD230 | `VCC / GND` | `3V3 / GND` | 3.3V | 5V 금지, **노드 간 3V3 분리 / GND만 공통** |
| VCU | ESP32-WROOM-32D | 좌측 모터 방향 | MDD10A (2채널) | `DIR1` | `GPIO 16` | 3.3V | 좌측 DC 모터 회전 방향 |
| VCU | ESP32-WROOM-32D | 좌측 모터 속도 | MDD10A (2채널) | `PWM1` | `GPIO 17` | 3.3V PWM | 좌측 DC 모터 속도 (10kΩ 풀다운 권장) |
| VCU | ESP32-WROOM-32D | 우측 모터 방향 | MDD10A (2채널) | `DIR2` | `GPIO 18` | 3.3V | 우측 DC 모터 회전 방향 |
| VCU | ESP32-WROOM-32D | 우측 모터 속도 | MDD10A (2채널) | `PWM2` | `GPIO 19` | 3.3V PWM | 우측 DC 모터 속도 (10kΩ 풀다운 권장) |
| VCU | ESP32-WROOM-32D | 좌측 엔코더 A | 좌측 모터 엔코더 | `ENC_L_A` | `GPIO 25` | 3.3V 입력 | 5V 출력 엔코더 시 `1kΩ/2kΩ` 분압 필수 |
| VCU | ESP32-WROOM-32D | 좌측 엔코더 B | 좌측 모터 엔코더 | `ENC_L_B` | `GPIO 26` | 3.3V 입력 | 5V 출력 엔코더 시 `1kΩ/2kΩ` 분압 필수 |
| VCU | ESP32-WROOM-32D | 우측 엔코더 A | 우측 모터 엔코더 | `ENC_R_A` | `GPIO 32` | 3.3V 입력 | 5V 출력 엔코더 시 `1kΩ/2kΩ` 분압 필수 |
| VCU | ESP32-WROOM-32D | 우측 엔코더 B | 우측 모터 엔코더 | `ENC_R_B` | `GPIO 33` | 3.3V 입력 | 5V 출력 엔코더 시 `1kΩ/2kΩ` 분압 필수 |
| BCM | ESP32-WROOM-32D | 브레이크등 | 브레이크등 LED | `LED_BRAKE` | `GPIO 25` | 3.3V 출력 | `220~330Ω` 직렬 저항 |
| BCM | ESP32-WROOM-32D | 좌측 깜빡이 | 좌측 방향지시등 LED | `LED_LEFT` | `GPIO 26` | 3.3V 출력 | `220~330Ω` 직렬 저항 |
| BCM | ESP32-WROOM-32D | 우측 깜빡이 | 우측 방향지시등 LED | `LED_RIGHT` | `GPIO 27` | 3.3V 출력 | `220~330Ω` 직렬 저항 |
| Cluster | T-Display-S3 (`ESP32-S3R8`) | 계기판 화면 | 내장 1.9" ST7789 | 8-bit 병렬 | 내장 고정 | 3.3V | `IO 5~9, 15, 38~42, 45~48` 외부 연결 금지 (배터리/5V 시 `IO15=HIGH`, BL=`IO38`) |
| Logger | ESP32-WROOM-32D | 공용 SPI 클럭 | NOR Flash & FRAM | `SPI_SCK` | `GPIO 18` | 3.3V | VSPI 버스 공유 |
| Logger | ESP32-WROOM-32D | 공용 SPI 입력 | NOR Flash & FRAM | `SPI_MISO` | `GPIO 19` | 3.3V | VSPI 버스 공유 |
| Logger | ESP32-WROOM-32D | 공용 SPI 출력 | NOR Flash & FRAM | `SPI_MOSI` | `GPIO 23` | 3.3V | VSPI 버스 공유 |
| Logger | ESP32-WROOM-32D | NOR 선택 | W25Qxx (3.3V JV) | `CS_NOR` | `GPIO 5` | 3.3V | `10kΩ` → 3.3V 풀업 권장 (1.8V JW 금지) |
| Logger | ESP32-WROOM-32D | FRAM 선택 | MB85RSxx (SPI) | `CS_FRAM` | `GPIO 17` | 3.3V | `10kΩ` → 3.3V 풀업 권장 (I2C RC 불가) |
| Logger | ESP32-WROOM-32D | 소비전력 측정 | 션트 저항 (`10Ω, 1%`) | `VCC_SENSE` | 메모리 3V3 직렬 | 3.3V | 오실로스코프 `CH1 - CH2` Math 측정 (GND 클립은 회로 GND에만 연결!) |

## 3. ESP32-WROOM-32D 회피 핀

- **내부 플래시 전용 (절대 금지)**: `GPIO 6, 7, 8, 9, 10, 11`
- **부팅 스트래핑 핀 (주의)**: `GPIO 0, 2, 5, 12, 15` (특히 `GPIO 12` HIGH 시 부팅 실패, `GPIO 5`는 부팅 시 HIGH 유지)
- **입력 전용 핀 (출력·내부 풀업 불가)**: `GPIO 34, 35, 36(VP), 39(VN)`
- **USB 시리얼 (업로드 충돌)**: `GPIO 1(TX0), GPIO 3(RX0)` *(ESP32-WROOM-32D 기준; ESP32-S3는 `GPIO 43/44`)*

## 4. 전원 인가 전 필수 점검

1. 전원 OFF 상태에서 `CAN_H`–`CAN_L` 합성 저항 **약 60Ω** 확인.
2. 830홀 브레드보드 레일 중앙 끊김 시 점퍼 브릿지 확인.
3. 노드 간 `3V3` 분리 및 **공통 GND** 연결 확인.
4. `MDD10A` 모터 전원은 배터리 직결(브레드보드 미경유), 로직 GND만 ESP32와 연결.
5. Logger 오실로스코프 프로브 GND 클립은 반드시 회로 GND에만 연결(3.3V 션트 라인 직접 연결 시 단락 주의).
