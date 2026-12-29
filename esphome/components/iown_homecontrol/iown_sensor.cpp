/**
 * @file iown_sensor.cpp
 * @brief Diagnostic sensors for the io-homecontrol hub - implementation
 */

#include "iown_sensor.h"

namespace esphome {
namespace iown_homecontrol {

static const char *const TAG = "iown_homecontrol.sensor";

void IOWNSensor::update() {
  if (this->hub_ == nullptr) {
    return;
  }

  // There is no "last RSSI" until a frame has arrived. Publishing the initial 0
  // would show a perfect 0 dBm link in Home Assistant - and in its history -
  // for as long as the air stays quiet, so the sensor stays unknown instead.
  if (this->rssi_sensor_ != nullptr && this->hub_->frames_received() > 0) {
    this->rssi_sensor_->publish_state(this->hub_->last_rssi());
  }
  if (this->frames_received_sensor_ != nullptr) {
    this->frames_received_sensor_->publish_state(this->hub_->frames_received());
  }
  if (this->crc_errors_sensor_ != nullptr) {
    this->crc_errors_sensor_->publish_state(this->hub_->crc_errors());
  }
  if (this->mac_errors_sensor_ != nullptr) {
    this->mac_errors_sensor_->publish_state(this->hub_->mac_errors());
  }
  if (this->replay_errors_sensor_ != nullptr) {
    this->replay_errors_sensor_->publish_state(this->hub_->replay_errors());
  }
  if (this->rolling_code_sensor_ != nullptr) {
    this->rolling_code_sensor_->publish_state(this->hub_->rolling_code());
  }
}

void IOWNSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "io-homecontrol diagnostics:");
  LOG_UPDATE_INTERVAL(this);
  LOG_SENSOR("  ", "RSSI", this->rssi_sensor_);
  LOG_SENSOR("  ", "Frames received", this->frames_received_sensor_);
  LOG_SENSOR("  ", "CRC errors", this->crc_errors_sensor_);
  LOG_SENSOR("  ", "MAC errors", this->mac_errors_sensor_);
  LOG_SENSOR("  ", "Replay errors", this->replay_errors_sensor_);
  LOG_SENSOR("  ", "Rolling code", this->rolling_code_sensor_);
}

}  // namespace iown_homecontrol
}  // namespace esphome
