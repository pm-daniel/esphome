#include "ad7699.h"
#include "esphome/core/log.h"

namespace esphome {
namespace ad7699 {

static const char *const TAG = "ad7699";

void AD7699::setup() {
  ESP_LOGCONFIG(TAG, "Setting up AD7699...");
  ESP_LOGCONFIG(TAG, "  SPI: 4MHz, Mode 0, MSB first");

  // Setup SPI - this configures CS pin (CNV)
  this->spi_setup();

  // Build default config register
  this->config_ = this->build_config_(AD7699_MULTIPLEXER_IN0, AD7699_INCC_UNIPOLAR_GND, false);
  ESP_LOGD(TAG, "Default config register: 0x%04X (readback: %s)", this->config_,
           this->config_readback_ ? "enabled" : "disabled");

  // AD7699 timing with ESPHome SPI:
  // ESPHome SPI works as: enable() -> transfer -> disable()
  // - enable() = CS LOW (acquire bus)
  // - disable() = CS HIGH (release bus, rising edge starts next conversion)
  //
  // This implements a pipelined approach:
  // 1. enable() - CS LOW
  // 2. transfer - write next config, read previous result
  // 3. disable() - CS HIGH, starts conversion for the config we just wrote
  //
  // First few results will be invalid until pipeline fills.

  ESP_LOGD(TAG, "Running initialization sequence...");

  // Run initialization transfers to fill pipeline
  for (int i = 0; i < 5; i++) {
    this->enable();
    if (this->config_readback_) {
      uint8_t data[4] = {static_cast<uint8_t>((this->config_ >> 8) & 0xFF), static_cast<uint8_t>(this->config_ & 0xFF),
                         0x00, 0x00};
      this->transfer_array(data, 4);
    } else {
      uint8_t data[2] = {static_cast<uint8_t>((this->config_ >> 8) & 0xFF), static_cast<uint8_t>(this->config_ & 0xFF)};
      this->transfer_array(data, 2);
    }
    this->disable();
    // delayMicroseconds(2);  // Wait for conversion
  }

  ESP_LOGCONFIG(TAG, "AD7699 initialization complete");
}

void AD7699::dump_config() {
  ESP_LOGCONFIG(TAG, "AD7699:");
  LOG_PIN("  CS (CNV) Pin: ", this->cs_);
  ESP_LOGCONFIG(TAG, "  Reference Voltage: %.3fV", this->vref_);
  ESP_LOGCONFIG(TAG, "  Bandwidth: %s", this->bandwidth_ == AD7699_BW_FULL ? "Full" : "1/4");

  const char *ref_str = "Unknown";
  switch (this->reference_) {
    case AD7699_REF_INTERNAL_TEMP_ON:
      ref_str = "Internal 4.096V + Temp";
      break;
    case AD7699_REF_EXTERNAL_TEMP_ON:
      ref_str = "External + Temp";
      break;
    case AD7699_REF_EXTERNAL_BUF_TEMP_ON:
      ref_str = "External Buffered + Temp";
      break;
    case AD7699_REF_EXTERNAL:
      ref_str = "External";
      break;
    case AD7699_REF_EXTERNAL_BUFFERED:
      ref_str = "External Buffered";
      break;
  }
  ESP_LOGCONFIG(TAG, "  Reference: %s", ref_str);
  ESP_LOGCONFIG(TAG, "  Config Readback: %s (%d-bit transfers)", this->config_readback_ ? "Enabled" : "Disabled",
                this->config_readback_ ? 32 : 16);
}

uint16_t AD7699::build_config_(AD7699Multiplexer channel, AD7699InputConfig input_config, bool temperature_mode) {
  // CFG register format (14 bits, MSB first):
  // Bit 13: CFG (1 = update config)
  // Bits 12-10: INCC (input configuration)
  // Bits 9-7: INx (channel selection)
  // Bit 6: BW (bandwidth)
  // Bits 5-3: REF (reference selection)
  // Bits 2-1: SEQ (sequencer)
  // Bit 0: RB (readback, 0=enabled, 1=disabled)

  uint16_t cfg = 0;

  cfg |= 0b1 << 13;  // CFG update bit

  if (temperature_mode) {
    cfg |= AD7699_INCC_TEMP_SENSOR << 10;
    cfg |= (channel & 0b111) << 7;
    cfg |= static_cast<uint16_t>(this->bandwidth_) << 6;
    cfg |= AD7699_REF_INTERNAL_TEMP_ON << 3;
    cfg |= AD7699_SEQ_DISABLE << 1;
    cfg |= (this->config_readback_ ? 0 : 1);  // RB: 0=readback enabled, 1=disabled
    cfg <<= 2;  // Shift left to align with 16-bit transfer (LSB will be ignored by AD7699)
    return cfg;
  } else {
    cfg |= (input_config & 0b111) << 10;
  }

  cfg |= (channel & 0b111) << 7;
  cfg |= static_cast<uint16_t>(this->bandwidth_) << 6;
  cfg |= this->reference_ << 3;
  cfg |= AD7699_SEQ_DISABLE << 1;
  cfg |= (this->config_readback_ ? 0 : 1);  // RB: 0=readback enabled, 1=disabled
  cfg <<= 2;                                // Shift left to align with 16-bit transfer (LSB will be ignored by AD7699)

  return cfg;
}

float AD7699::request_measurement(AD7699Multiplexer channel, AD7699InputConfig input_config, bool temperature_mode) {
  uint16_t next_config = this->build_config_(channel, input_config, temperature_mode);

  // Pipelined operation:
  // 1. enable() - CS LOW, acquire SPI bus
  // 2. transfer - write config for NEXT reading, read PREVIOUS result
  // 3. disable() - CS HIGH, release bus, starts conversion
  //
  // Note: Due to pipelining, we need two transfers to get a valid reading.
  // First transfer writes the config, second transfer reads the result.

  uint16_t raw_result;

  // First transfer: write the desired config (result is from previous config)
  this->enable();
  if (this->config_readback_) {
    uint8_t data[4] = {static_cast<uint8_t>((next_config >> 8) & 0xFF), static_cast<uint8_t>(next_config & 0xFF), 0x00,
                       0x00};
    this->transfer_array(data, 4);
  } else {
    uint8_t data[2] = {static_cast<uint8_t>((next_config >> 8) & 0xFF), static_cast<uint8_t>(next_config & 0xFF)};
    this->transfer_array(data, 2);
  }
  this->disable();
  this->enable();
  if (this->config_readback_) {
    uint8_t data[4] = {static_cast<uint8_t>((next_config >> 8) & 0xFF), static_cast<uint8_t>(next_config & 0xFF), 0x00,
                       0x00};
    this->transfer_array(data, 4);
  } else {
    uint8_t data[2] = {static_cast<uint8_t>((next_config >> 8) & 0xFF), static_cast<uint8_t>(next_config & 0xFF)};
    this->transfer_array(data, 2);
  }
  this->disable();

  // Wait for conversion to complete
  // delayMicroseconds(2);

  // Second transfer: read the result for the config we just wrote
  this->enable();
  if (this->config_readback_) {
    uint8_t data[4] = {static_cast<uint8_t>((next_config >> 8) & 0xFF), static_cast<uint8_t>(next_config & 0xFF), 0x00,
                       0x00};
    this->transfer_array(data, 4);
    raw_result = (static_cast<uint16_t>(data[0]) << 8) | data[1];

    uint16_t config_readback = ((static_cast<uint16_t>(data[2]) << 8) | data[3]) >> 2;
    ESP_LOGV(TAG, "Config readback: 0x%04X", config_readback & 0x3FFF);
  } else {
    uint8_t data[2] = {static_cast<uint8_t>((next_config >> 8) & 0xFF), static_cast<uint8_t>(next_config & 0xFF)};
    this->transfer_array(data, 2);
    raw_result = (static_cast<uint16_t>(data[0]) << 8) | data[1];
  }
  this->disable();

  // Convert to voltage/temperature
  if (temperature_mode) {
    // Temperature sensor output: ~283mV at 25°C, 1mV/°C
    float voltage = (raw_result / 65536.0f) * 4.096f;  // Using internal 4.096V reference
    float temp_mv = voltage * 1000.0f;
    float temperature = ((temp_mv - 283.0f) / 1.0f) + 25.0f;

    ESP_LOGD(TAG, "Temperature: %.2f°C (raw: 0x%04X, voltage: %.3fV)", temperature, raw_result, voltage);
    return temperature;
  } else {
    float voltage;
    if (input_config == AD7699_INCC_BIPOLAR_DIFF_PAIRS || input_config == AD7699_INCC_BIPOLAR_COM) {
      // Bipolar mode: twos complement
      auto signed_result = static_cast<int16_t>(raw_result);
      voltage = (signed_result / 32768.0f) * this->vref_;
    } else {
      // Unipolar mode: straight binary
      voltage = (raw_result / 65536.0f) * this->vref_;
    }

    ESP_LOGD(TAG, "Channel %d: %.6fV (raw: 0x%04X)", channel, voltage, raw_result);
    return voltage;
  }
}

}  // namespace ad7699
}  // namespace esphome
