#include "can_communication.h"
#include <driver/twai.h>

#ifndef RC_TWAI_LOOPBACK
#define RC_TWAI_LOOPBACK 0
#endif
#ifndef RC_CAN_HARDWARE_ENABLE
#define RC_CAN_HARDWARE_ENABLE 0
#endif
#ifndef TWAI_TX_PIN
#define TWAI_TX_PIN 1
#endif
#ifndef TWAI_RX_PIN
#define TWAI_RX_PIN 2
#endif

namespace {
constexpr uint8_t kLoopbackMagic = 0x5A;

bool ready = false;
bool dataReceived = false;
uint16_t currentSpeedCentiKmh = 0;
int16_t lRpm = 0;
int16_t rRpm = 0;
char currentGear = 'P';
uint32_t lastRxMs = 0;
uint32_t lastTest = 0;
uint32_t lastStatusCheck = 0;
uint8_t counter = 0;
}  // namespace

namespace CanCommunication {
void begin() {
  ready = false;
  dataReceived = false;
  lastRxMs = 0;

#if RC_TWAI_LOOPBACK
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
  Serial.printf("Cluster TWAI 내부 Loopback 시작 (TX=GPIO%d, RX=GPIO%d)\n", TWAI_TX_PIN, TWAI_RX_PIN);
#elif RC_CAN_HARDWARE_ENABLE
  twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(
      (gpio_num_t)TWAI_TX_PIN, (gpio_num_t)TWAI_RX_PIN, TWAI_MODE_NORMAL);
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&general, &timing, &filter) != ESP_OK) {
    Serial.println("Cluster TWAI driver_install 실패");
    return;
  }
  if (twai_start() != ESP_OK) {
    Serial.println("Cluster TWAI start 실패");
    twai_driver_uninstall();
    return;
  }
  ready = true;
  Serial.printf("Cluster TWAI 정상 모드 시작 (500kbps, TX=GPIO%d, RX=GPIO%d)\n", TWAI_TX_PIN, TWAI_RX_PIN);
#else
  Serial.println("Cluster TWAI 비활성 (safe_no_can 모드)");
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
  twai_message_t msg = {};
  while (twai_receive(&msg, 0) == ESP_OK) {
    if (msg.extd || msg.rtr) continue;

    if (msg.identifier == 0x100 && msg.data_length_code == 8) {
      currentSpeedCentiKmh = static_cast<uint16_t>((static_cast<uint16_t>(msg.data[0]) << 8) | msg.data[1]);
      lRpm = static_cast<int16_t>((static_cast<uint16_t>(msg.data[2]) << 8) | msg.data[3]);
      rRpm = static_cast<int16_t>((static_cast<uint16_t>(msg.data[4]) << 8) | msg.data[5]);
      dataReceived = true;
      lastRxMs = millis();
    } else if (msg.identifier == 0x101 && msg.data_length_code == 1) {
      static constexpr char kGears[4] = {'P', 'R', 'N', 'D'};
      if (msg.data[0] < 4) {
        currentGear = kGears[msg.data[0]];
        dataReceived = true;
        lastRxMs = millis();
      }
    }
  }

  if (millis() - lastStatusCheck >= 500) {
    lastStatusCheck = millis();
    twai_status_info_t status = {};
    if (twai_get_status_info(&status) == ESP_OK) {
      if (status.state == TWAI_STATE_BUS_OFF) {
        Serial.println("Cluster CAN 오류: BUS_OFF 감지, 복구 시도");
        twai_initiate_recovery();
      } else if (status.state == TWAI_STATE_STOPPED) {
        if (twai_start() == ESP_OK) Serial.println("Cluster CAN 버스 복구 완료");
      }
    }
  }
#endif
}

bool isReady() { return ready; }
bool hasReceivedData() { return dataReceived; }
bool isTimedOut(uint32_t timeoutMs) {
  return !dataReceived || (millis() - lastRxMs > timeoutMs);
}
uint16_t speedCentiKmh() { return currentSpeedCentiKmh; }
float vehicleSpeedKmh() { return static_cast<float>(currentSpeedCentiKmh) / 100.0f; }
int16_t leftRpm() { return lRpm; }
int16_t rightRpm() { return rRpm; }
char gear() { return currentGear; }
}  // namespace CanCommunication
