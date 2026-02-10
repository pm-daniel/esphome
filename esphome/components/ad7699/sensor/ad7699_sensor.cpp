#include "ad7699_sensor.h"

#include "esphome/core/log.h"

namespace esphome {
namespace ad7699 {

static const char *const TAG = "ad7699.sensor";

void AD7699Sensor::dump_config() {
  LOG_SENSOR("  ", "AD7699 Sensor", this);

  const char *input_config_str = "Unknown";
  switch (this->input_config_) {
    case AD7699_INCC_BIPOLAR_DIFF_PAIRS:
      input_config_str = "Bipolar Differential Pairs";
      break;
    case AD7699_INCC_BIPOLAR_COM:
      input_config_str = "Bipolar COM";
      break;
    case AD7699_INCC_TEMP_SENSOR:
      input_config_str = "Temperature Sensor";
      break;
    case AD7699_INCC_UNIPOLAR_DIFF_PAIRS:
      input_config_str = "Unipolar Differential Pairs";
      break;
    case AD7699_INCC_UNIPOLAR_COM_GND:
      input_config_str = "Unipolar COM (GND sense)";
      break;
    case AD7699_INCC_UNIPOLAR_GND:
      input_config_str = "Unipolar to GND";
      break;
  }

  if (this->temperature_mode_) {
    ESP_LOGCONFIG(TAG, "    Mode: Temperature Sensor");
  } else {
    ESP_LOGCONFIG(TAG, "    Channel: IN%u", this->channel_);
    ESP_LOGCONFIG(TAG, "    Input Config: %s", input_config_str);
  }
}

float AD7699Sensor::sample() {
  return this->parent_->request_measurement(this->channel_, this->input_config_, this->temperature_mode_);
}

void AD7699Sensor::update() {
  float v = this->sample();
  if (!std::isnan(v)) {
    if (this->temperature_mode_) {
      ESP_LOGD(TAG, "'%s': Got Temperature=%.2f°C", this->get_name().c_str(), v);
    } else {
      ESP_LOGD(TAG, "'%s': Got Voltage=%.6fV", this->get_name().c_str(), v);
    }
    this->publish_state(v);
  }
}

}  // namespace ad7699
}  // namespace esphome
