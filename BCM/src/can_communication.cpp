#include "can_communication.h"
#include <driver/twai.h>

#ifndef RC_TWAI_LOOPBACK
#define RC_TWAI_LOOPBACK 0
#endif
#ifndef RC_CAN_HARDWARE_ENABLE
#define RC_CAN_HARDWARE_ENABLE 0
#endif
#ifndef TWAI_TX_PIN
#define TWAI_TX_PIN -1
#endif
#ifndef TWAI_RX_PIN
#define TWAI_RX_PIN -1
#endif

namespace {
bool ready = false, commandReceived = false;
bool brake = false, left = false, right = false, hazard = false;
uint32_t lastTest = 0;
uint8_t counter = 0;
}
namespace CanCommunication {
void begin() {
#if RC_TWAI_LOOPBACK
  // 시험 전용 GPIO에 TWAI 신호 경로를 설정합니다. 외부 선/트랜시버는 연결하지 않습니다.
  if (TWAI_TX_PIN < 0 || TWAI_RX_PIN < 0) {
    Serial.println("TWAI Loopback 미시작: 시험용 TX/RX 핀 번호가 필요합니다"); return;
  }
  twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)TWAI_TX_PIN,
      (gpio_num_t)TWAI_RX_PIN, TWAI_MODE_NO_ACK);
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  const esp_err_t installResult = twai_driver_install(&general, &timing, &filter);
  if (installResult != ESP_OK) {
    Serial.printf("TWAI driver_install 실패: %s (0x%x)\n", esp_err_to_name(installResult), installResult); return;
  }
  const esp_err_t startResult = twai_start();
  if (startResult != ESP_OK) {
    Serial.printf("TWAI start 실패: %s (0x%x)\n", esp_err_to_name(startResult), startResult);
    twai_driver_uninstall(); return;
  }
  ready = true; Serial.println("TWAI 내부 Loopback 시작 (실제 버스 통신 아님)");
#else
#if RC_CAN_HARDWARE_ENABLE
  if (TWAI_TX_PIN < 0 || TWAI_RX_PIN < 0) {
    Serial.println("TWAI 미시작: TWAI_TX_PIN/TWAI_RX_PIN 설정이 필요합니다"); return;
  }
  twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)TWAI_TX_PIN,
      (gpio_num_t)TWAI_RX_PIN, TWAI_MODE_NORMAL);
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&general, &timing, &filter) != ESP_OK || twai_start() != ESP_OK) {
    Serial.println("TWAI 초기화 실패"); return;
  }
  ready = true; Serial.println("TWAI 정상 모드 시작");
#else
  Serial.println("TWAI 비활성: 트랜시버/배선 확인 전에는 CAN을 시작하지 않습니다");
#endif
#endif
}
void update() {
#if RC_TWAI_LOOPBACK
  if (!ready || millis() - lastTest < 1000) return;
  lastTest = millis();
  twai_message_t sent = {};
  sent.identifier = 0x7A0; sent.self = 1; sent.data_length_code = 2;
  sent.data[0] = 0x5A; sent.data[1] = counter++;
  if (twai_transmit(&sent, pdMS_TO_TICKS(20)) != ESP_OK) { Serial.println("Loopback 송신 실패"); return; }
  twai_message_t received = {};
  if (twai_receive(&received, pdMS_TO_TICKS(20)) == ESP_OK && received.identifier == 0x7A0 &&
      received.data_length_code == 2 && received.data[0] == 0x5A)
    Serial.printf("Loopback PASS counter=%u\n", received.data[1]);
  else Serial.println("Loopback 수신 불일치/시간 초과");
#elif RC_CAN_HARDWARE_ENABLE
  if (!ready) return;
  twai_message_t message = {};
  while (twai_receive(&message, 0) == ESP_OK) {
    if (message.extd || message.rtr || message.identifier != 0x102 || message.data_length_code != 1) continue;
    const uint8_t flags = message.data[0];
    brake = (flags & 0x01) != 0; left = (flags & 0x02) != 0;
    right = (flags & 0x04) != 0; hazard = (flags & 0x08) != 0;
    commandReceived = true;
  }
#endif
}
bool isReady() { return ready; }
bool receivedBodyCommand() { return commandReceived; }
bool brakeCommand() { return brake; }
bool leftCommand() { return left; }
bool rightCommand() { return right; }
bool hazardCommand() { return hazard; }
}
