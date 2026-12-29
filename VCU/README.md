# VCU

ESP32-WROOM-32D용 PlatformIO 프로젝트입니다. 기본 환경은 `esp32dev`이며 ESP32 Dev Module 대상으로 컴파일합니다.

## 실행 흐름

`setup()`에서 시리얼, 안전 정지 모터, 엔코더 placeholder, Wi-Fi AP, CAN 모듈을 초기화합니다. `loop()`는 입력을 읽고 1초 동안 조종 명령이 없거나 Wi-Fi 단말 연결이 끊기면 P/브레이크 상태로 바꿉니다. 모터 모듈은 하드웨어 설정 전까지 어떤 경우에도 GPIO를 구동하지 않습니다.

AP `RC-CAR-VCU`에 암호 `rc-car-esp32`로 연결한 뒤 `192.168.4.1`을 엽니다. 이 화면은 초기 시험용이며 인증/운영 보안 기능은 포함하지 않습니다.

## CAN Loopback 준비

`platformio.ini`의 `twai_loopback`은 컨트롤러 자체 수신 요청(Self Reception Request) 시험입니다. 시험 환경은 GPIO 21/22를 TWAI 신호 경로로 지정하지만 외부 배선이나 트랜시버를 연결하지 않습니다. 이 두 번호는 Loopback 실행용일 뿐 실제 CAN 배선 핀 확정값이 아닙니다. `pio run -e twai_loopback -t upload` 후 시리얼 모니터를 확인합니다. 기본 `esp32dev` 환경에서는 CAN 드라이버를 시작하지 않습니다.

## 핀 설정 대기 항목

모터 드라이버 PWM/DIR, 좌우 엔코더 입력, TWAI TX/RX는 아직 확정하지 않았습니다. 드라이버 종류, 엔코더 PPR/휠 둘레, 전기 배선을 확인한 뒤 구현을 진행하세요.
