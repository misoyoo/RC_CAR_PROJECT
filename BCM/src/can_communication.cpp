#include "can_communication.h"
#include <driver/twai.h>

#ifndef RC_TWAI_LOOPBACK
#define RC_TWAI_LOOPBACK 0
#endif
#ifndef RC_CAN_HARDWARE_ENABLE
#define RC_CAN_HARDWARE_ENABLE 0
#endif
#ifndef TWAI_TX_PIN
#define TWAI_TX_PIN 21
#endif
#ifndef TWAI_RX_PIN
#define TWAI_RX_PIN 22
#endif

namespace {
constexpr uint8_t kLoopbackMagic = 0x5A;

bool ready = false;
bool commandReceived = false;
bool brake = false;
bool left = false;
bool right = false;
bool hazard = false;
uint32_t lastCommandMs = 0;
uint32_t lastTest = 0;
uint32_t lastStatusCheck = 0;
uint8_t counter = 0;
}  // namespace

namespace CanCommunication {
void begin() {
  ready = false;
  commandReceived = false;
  lastCommandMs = 0;

#if RC_TWAI_LOOPBACK
  if (TWAI_TX_PIN < 0 || TWAI_RX_PIN < 0) {
    Serial.println("TWAI Loopback 미시작: TX/RX 핀 번호가 필요합니다");
    return;
  }
  twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(
      (gpio_num_t)TWAI_TX_PIN, (gpio_num_t)TWAI_RX_PIN, TWAI_MODE_NO_ACK);
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  const esp_err_t installResult = twai_driver_install(&general, &timing, &filter);
  if (installResult != ESP_OK) {
    Serial.printf("TWAI driver_install 실패: %s (0x%x)\n", esp_err_to_name(installResult), installResult);
    return;
  }
  const esp_err_t startResult = twai_start();
  if (startResult != ESP_OK) {
    Serial.printf("TWAI start 실패: %s (0x%x)\n", esp_err_to_name(startResult), startResult);
    twai_driver_uninstall();
    return;
  }
  ready = true;
  Serial.printf("TWAI 내부 Loopback 시작 (TX=%d, RX=%d, 실제 버스 통신 아님)\n", TWAI_TX_PIN, TWAI_RX_PIN);
#elif RC_CAN_HARDWARE_ENABLE
  if (TWAI_TX_PIN < 0 || TWAI_RX_PIN < 0) {
    Serial.println("TWAI 미시작: TWAI_TX_PIN/TWAI_RX_PIN 설정이 필요합니다");
    return;
  }
  twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(
      (gpio_num_t)TWAI_TX_PIN, (gpio_num_t)TWAI_RX_PIN, TWAI_MODE_NORMAL);
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&general, &timing, &filter) != ESP_OK) {
    Serial.println("TWAI driver_install 실패");
    return;
  }
  if (twai_start() != ESP_OK) {
    Serial.println("TWAI start 실패");
    twai_driver_uninstall();
    return;
  }
  ready = true;
  Serial.printf("TWAI 정상 모드 시작 (500kbps, TX=GPIO%d, RX=GPIO%d)\n", TWAI_TX_PIN, TWAI_RX_PIN);
#else
  Serial.println("TWAI 비활성 (safe_no_can 모드)");
#endif
}

void update() {
#if RC_TWAI_LOOPBACK
  if (!ready || millis() - lastTest < 1000) return;
  lastTest = millis();
  twai_message_t sent = {};
  sent.identifier = 0x7A0;
  sent.self = 1;
  sent.data_length_code = 2;
  sent.data[0] = kLoopbackMagic;
  sent.data[1] = counter++;
  if (twai_transmit(&sent, pdMS_TO_TICKS(20)) != ESP_OK) {
    Serial.println("Loopback 송신 실패");
    return;
  }
  twai_message_t received = {};
  if (twai_receive(&received, pdMS_TO_TICKS(20)) == ESP_OK &&
      received.identifier == 0x7A0 &&
      received.data_length_code == 2 &&
      received.data[0] == kLoopbackMagic) {
    Serial.printf("Loopback PASS counter=%u\n", received.data[1]);
  } else {
    Serial.println("Loopback 수신 불일치/시간 초과");
  }
#elif RC_CAN_HARDWARE_ENABLE
  if (!ready) return;
  twai_message_t message = {};
  while (twai_receive(&message, 0) == ESP_OK) {
    if (message.extd || message.rtr || message.identifier != 0x102 || message.data_length_code != 1) {
      continue;
    }
    const uint8_t flags = message.data[0];
    brake = (flags & 0x01) != 0;
    left = (flags & 0x02) != 0;
    right = (flags & 0x04) != 0;
    hazard = (flags & 0x08) != 0;
    commandReceived = true;
    lastCommandMs = millis();
  }

  if (millis() - lastStatusCheck >= 500) {
    lastStatusCheck = millis();
    twai_status_info_t status = {};
    if (twai_get_status_info(&status) == ESP_OK) {
      if (status.state == TWAI_STATE_BUS_OFF) {
        Serial.println("BCM CAN 오류: BUS_OFF 감지, 복구 시도");
        twai_initiate_recovery();
      } else if (status.state == TWAI_STATE_STOPPED) {
        if (twai_start() == ESP_OK) Serial.println("BCM CAN 버스 복구 완료");
      }
    }
  }
#endif
}

bool isReady() { return ready; }
bool receivedBodyCommand() { return commandReceived; }
bool isTimedOut(uint32_t timeoutMs) {
  return !commandReceived || (millis() - lastCommandMs > timeoutMs);
}
uint32_t lastCommandMillis() { return lastCommandMs; }
bool brakeCommand() { return brake; }
bool leftCommand() { return left; }
bool rightCommand() { return right; }
bool hazardCommand() { return hazard; }
}  // namespace CanCommunication
