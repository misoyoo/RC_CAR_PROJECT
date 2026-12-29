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
bool ready = false;
uint32_t lastTest = 0;
uint8_t testCounter = 0;
esp_err_t transmit(uint32_t id, const uint8_t* data, uint8_t length, bool selfReception = false) {
  if (!ready) return ESP_ERR_INVALID_STATE;
  twai_message_t message = {};
  message.identifier = id; message.extd = 0; message.rtr = 0; message.data_length_code = length;
  message.self = selfReception;
  for (uint8_t i = 0; i < length; ++i) message.data[i] = data[i];
  return twai_transmit(&message, pdMS_TO_TICKS(100));
}
}

namespace CanCommunication {
void begin() {
#if RC_TWAI_LOOPBACK
  // 시험 전용으로 GPIO에 TWAI 신호 경로를 설정합니다. 외부 선/트랜시버는 연결하지 않습니다.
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
  Serial.println("TWAI 비활성: 트랜시버/배선 확인 전에는 실제 CAN을 시작하지 않습니다");
#endif
#endif
}
void update() {
#if RC_TWAI_LOOPBACK
  if (!ready) return;
  if (millis() - lastTest >= 1000) {
    lastTest = millis();
    const uint8_t payload[2] = {0xA5, testCounter++};
    const esp_err_t txResult = transmit(0x7A0, payload, sizeof(payload), true);
    if (txResult == ESP_OK) {
      twai_message_t received = {};
      if (twai_receive(&received, pdMS_TO_TICKS(20)) == ESP_OK && received.identifier == 0x7A0 &&
          received.data_length_code == 2 && received.data[0] == 0xA5)
        Serial.printf("Loopback PASS counter=%u\n", received.data[1]);
      else Serial.println("Loopback 수신 불일치/시간 초과");
    } else {
      twai_status_info_t status = {};
      const esp_err_t statusResult = twai_get_status_info(&status);
      Serial.printf("Loopback 송신 실패: %s (0x%x), status=%s state=%d tx_err=%u rx_err=%u tx_failed=%u bus_err=%u\n",
          esp_err_to_name(txResult), txResult, esp_err_to_name(statusResult), status.state,
          status.tx_error_counter, status.rx_error_counter, status.tx_failed_count, status.bus_error_count);
    }
  }
#endif
}
bool isReady() { return ready; }
void sendVehicleData(uint16_t speedCentiKmh, int16_t leftRpm, int16_t rightRpm) {
  uint8_t d[8] = {uint8_t(speedCentiKmh >> 8), uint8_t(speedCentiKmh),
      uint8_t(uint16_t(leftRpm) >> 8), uint8_t(leftRpm),
      uint8_t(uint16_t(rightRpm) >> 8), uint8_t(rightRpm), 0, 0};
  transmit(0x100, d, 8);
}
void sendGear(char gear) {
  uint8_t value = gear == 'R' ? 1 : gear == 'N' ? 2 : gear == 'D' ? 3 : 0;
  transmit(0x101, &value, 1);
}
void sendBodyCommand(bool brake, bool left, bool right, bool hazard) {
  const uint8_t flags = (brake ? 1 : 0) | (left ? 2 : 0) | (right ? 4 : 0) | (hazard ? 8 : 0);
  transmit(0x102, &flags, 1);
}
}
