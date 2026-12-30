# Logger (`ESP32-WROOM-32D`)

CAN 버스 주행 데이터를 수신해 **NOR Flash(`W25Qxx`)**와 **FRAM(`MB85RSxx`)**의 쓰기 지연·소비전력을 비교하기 위한 4번째 노드입니다.

## 확정 핀맵

| 기능 | 연결 부품 | 신호명 | GPIO | 비고 |
| --- | --- | --- | --- | --- |
| CAN 송수신 | SN65HVD230 | `CAN_TX / CAN_RX` | `GPIO 21 / 22` | 4노드 연결 시 모듈 내장 **120Ω 제거 필수** |
| 공용 SPI (VSPI) | NOR Flash & FRAM | `SCK / MISO / MOSI` | `GPIO 18 / 19 / 23` | 두 메모리가 버스 공유 |
| NOR Flash 선택 | W25Qxx (3.3V JV) | `CS_NOR` | `GPIO 5` | `10kΩ` → 3.3V 풀업 권장 (1.8V JW 금지) |
| FRAM 선택 | MB85RSxx (SPI) | `CS_FRAM` | `GPIO 17` | `10kΩ` → 3.3V 풀업 권장 (I2C용 MB85RC 불가) |
| 소비전력 측정 | 션트 저항 (`10Ω, 1%`) | `VCC_SENSE` | 메모리 3V3 직렬 | 테스트 점퍼로 NOR/FRAM 개별 측정 |

## 오실로스코프 측정 시 단락(쇼트) 주의

- 프로브 **CH1, CH2의 GND 클립은 모두 회로 GND**에만 연결합니다.
- 3.3V 션트 라인에 프로브 GND 클립을 직접 물리면 PC USB 접지와 대지 접지 루프로 3.3V가 단락됩니다.
- CH1 프로브는 션트 앞단, CH2 프로브는 션트 뒷단에 연결한 뒤 오실로스코프 **`CH1 - CH2` (Math)** 파형을 `10Ω`으로 나누어 전류를 계산합니다.
- 모듈에 전원 LED가 붙어 있다면 순수 메모리 소비전력 측정을 위해 LED를 제거하는 것을 권장합니다.

상세 배선도는 [../docs/RC_CAR_Breadboard_Wiring.html](../docs/RC_CAR_Breadboard_Wiring.html)의 `5. Logger` 탭을 참고하세요.
