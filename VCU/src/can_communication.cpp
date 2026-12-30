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
constexpr uint8_t kTxErrorThreshold = 3;

bool ready = false;
bool txQueueError = false;
bool busStatusError = false;
uint8_t consecutiveTxFailures = 0;
uint32_t lastTest = 0;
uint32_t lastStatusCheck = 0;
uint32_t lastHealthLog = 0;
uint8_t testCounter = 0;

esp_err_t transmit(uint32_t id, const uint8_t* data, uint8_t length, bool selfReception = false) {
  if (!ready) return ESP_ERR_INVALID_STATE;
  twai_message_t message = {};
  message.identifier = id;
  message.extd = 0;
  message.rtr = 0;
  message.data_length_code = length;
  message.self = selfReception;
  for (uint8_t i = 0; i < length; ++i) message.data[i] = data[i];
  const TickType_t waitTicks = selfReception ? pdMS_TO_TICKS(20) : pdMS_TO_TICKS(2);
  const esp_err_t result = twai_transmit(&message, waitTicks);
  if (!selfReception) {
    if (result == ESP_OK) {
      consecutiveTxFailures = 0;
      txQueueError = false;
    } else {
      if (consecutiveTxFailures < 255) ++consecutiveTxFailures;
      if (consecutiveTxFailures >= kTxErrorThreshold) txQueueError = true;
    }
  }
  return result;
}
}  // namespace

namespace CanCommunication {
void begin() {
  ready = false;
  txQueueError = false;
  busStatusError = false;
  consecutiveTxFailures = 0;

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
    busStatusError = true;
    return;
  }
  twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(
      (gpio_num_t)TWAI_TX_PIN, (gpio_num_t)TWAI_RX_PIN, TWAI_MODE_NORMAL);
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&general, &timing, &filter) != ESP_OK) {
    Serial.println("TWAI driver_install 실패");
    busStatusError = true;
    return;
  }
  if (twai_start() != ESP_OK) {
    Serial.println("TWAI start 실패");
    twai_driver_uninstall();
    busStatusError = true;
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
  if (!ready) return;
  if (millis() - lastTest >= 1000) {
    lastTest = millis();
    const uint8_t payload[2] = {kLoopbackMagic, testCounter++};
    const esp_err_t txResult = transmit(0x7A0, payload, sizeof(payload), true);
    if (txResult == ESP_OK) {
      twai_message_t received = {};
      if (twai_receive(&received, pdMS_TO_TICKS(20)) == ESP_OK &&
          received.identifier == 0x7A0 &&
          received.data_length_code == 2 &&
          received.data[0] == kLoopbackMagic) {
        Serial.printf("Loopback PASS counter=%u\n", received.data[1]);
      } else {
        Serial.println("Loopback 수신 불일치/시간 초과");
      }
    } else {
      twai_status_info_t status = {};
      const esp_err_t statusResult = twai_get_status_info(&status);
      Serial.printf("Loopback 송신 실패: %s (0x%x), status=%s state=%d tx_err=%u rx_err=%u\n",
          esp_err_to_name(txResult), txResult, esp_err_to_name(statusResult),
          status.state, status.tx_error_counter, status.rx_error_counter);
    }
  }
#elif RC_CAN_HARDWARE_ENABLE
  if (!ready || millis() - lastStatusCheck < 500) return;
  lastStatusCheck = millis();
  twai_status_info_t status = {};
  if (twai_get_status_info(&status) != ESP_OK) return;
  if (status.state == TWAI_STATE_BUS_OFF) {
    busStatusError = true;
    Serial.println("CAN 오류: BUS_OFF 감지, 복구 시도");
    twai_initiate_recovery();
  } else if (status.state == TWAI_STATE_STOPPED) {
    busStatusError = true;
    if (twai_start() == ESP_OK) {
      Serial.println("CAN 버스 복구 완료");
      consecutiveTxFailures = 0;
      txQueueError = false;
    }
  } else if (status.tx_error_counter >= 96 || status.rx_error_counter >= 96) {
    busStatusError = true;
  } else if (status.state == TWAI_STATE_RUNNING) {
    busStatusError = false;
  }

  if (millis() - lastHealthLog >= 2000) {
    lastHealthLog = millis();
    Serial.printf("CAN 상태: state=%d TX대기=%u TX실패=%u tx_err=%u rx_err=%u bus_err=%u\n",
        status.state, status.msgs_to_tx, status.tx_failed_count,
        status.tx_error_counter, status.rx_error_counter, status.bus_error_count);
  }
#endif
}

bool isReady() { return ready; }
bool hasCommError() { return txQueueError || busStatusError; }

void sendVehicleData(uint16_t speedCentiKmh, int16_t leftRpm, int16_t rightRpm) {
#if RC_TWAI_LOOPBACK
  (void)speedCentiKmh; (void)leftRpm; (void)rightRpm;
  return;
#else
  const uint8_t d[8] = {
      static_cast<uint8_t>(speedCentiKmh >> 8),
      static_cast<uint8_t>(speedCentiKmh & 0xFF),
      static_cast<uint8_t>(static_cast<uint16_t>(leftRpm) >> 8),
      static_cast<uint8_t>(static_cast<uint16_t>(leftRpm) & 0xFF),
      static_cast<uint8_t>(static_cast<uint16_t>(rightRpm) >> 8),
      static_cast<uint8_t>(static_cast<uint16_t>(rightRpm) & 0xFF),
      0,
      0};
  transmit(0x100, d, 8);
#endif
}

void sendGear(char gear) {
#if RC_TWAI_LOOPBACK
  (void)gear;
  return;
#else
  const uint8_t value = (gear == 'R') ? 1 : (gear == 'N') ? 2 : (gear == 'D') ? 3 : 0;
  transmit(0x101, &value, 1);
#endif
}

void sendBodyCommand(bool brake, bool left, bool right, bool hazard) {
#if RC_TWAI_LOOPBACK
  (void)brake; (void)left; (void)right; (void)hazard;
  return;
#else
  const uint8_t flags = (brake ? 0x01 : 0) | (left ? 0x02 : 0) |
                        (right ? 0x04 : 0) | (hazard ? 0x08 : 0);
  transmit(0x102, &flags, 1);
#endif
}
}  // namespace CanCommunication
