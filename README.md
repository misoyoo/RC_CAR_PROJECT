# RC_CAR_PROJECT

ESP32 3개로 구성하는 소형 RC카 ECU 프로젝트의 작업 공간입니다. 각 ECU 폴더는 독립된 PlatformIO 프로젝트입니다.

## 현재 상태

- VCU와 BCM의 기본 펌웨어 골격을 구성했습니다.
- 실제 CAN 통신은 기본 빌드에서 초기화하지 않습니다. SN65HVD230 연결 후 핀과 트랜시버 배선을 확인해야 합니다.
- TWAI 자체 수신 요청 Loopback은 `twai_loopback` 환경을 선택해 실행할 수 있게 준비되어 있습니다. 물리 CAN 핀 설정은 필요하지 않습니다.
- 모터 출력은 항상 비활성화되어 있으며, 드라이버/핀 설정이 확정되기 전에는 모터를 구동하지 않습니다.
- Cluster는 하드웨어 도착 전이므로 문서만 준비했습니다.

CAN 데이터의 바이트 순서, 단위, 비트 정의는 `docs/CAN_Message_Specification.md`를 참고하세요.
