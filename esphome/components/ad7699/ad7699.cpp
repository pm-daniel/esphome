#include "ad7699.h"
#include "esphome/core/log.h"

namespace esphome {
namespace ad7699 {

static const char *const TAG = "ad7699";

void AD7699::setup() {
  ESP_LOGCONFIG(TAG, "Setting up AD7699...");
  this->spi_setup();

  // Build default config for initialization
  uint16_t init_config = this->build_config_(AD7699_MULTIPLEXER_IN0, AD7699_INCC_UNIPOLAR_GND, false);

  // Run initialization sequence to fill the pipeline
  // AD7699 needs several conversions to stabilize
  for (int i = 0; i < 5; i++) {
    this->enable();
    if (this->config_readback_) {
      uint8_t data[4] = {
          static_cast<uint8_t>((init_config >> 8) & 0xFF),
          static_cast<uint8_t>(init_config & 0xFF),
          0x00,
          0x00,
      };
      this->transfer_array(data, 4);
    } else {
      uint8_t data[2] = {
          static_cast<uint8_t>((init_config >> 8) & 0xFF),
          static_cast<uint8_t>(init_config & 0xFF),
      };
      this->transfer_array(data, 2);
    }
    this->disable();
  }
}

void AD7699::dump_config() {
  ESP_LOGCONFIG(TAG, "AD7699:");
  LOG_PIN("  CS Pin: ", this->cs_);
  ESP_LOGCONFIG(TAG, "  Reference Voltage: %.3fV", this->vref_);
  ESP_LOGCONFIG(TAG, "  Bandwidth: %s", this->bandwidth_ == AD7699_BW_FULL ? "Full" : "1/4");

  const char *ref_str;
  switch (this->reference_) {
    case AD7699_REF_INTERNAL_TEMP_ON:
      ref_str = "Internal 4.096V";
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
    default:
      ref_str = "Unknown";
      break;
  }
  ESP_LOGCONFIG(TAG, "  Reference: %s", ref_str);
  ESP_LOGCONFIG(TAG, "  Config Readback: %s", this->config_readback_ ? "Yes" : "No");
}

uint16_t AD7699::build_config_(AD7699Multiplexer channel, AD7699InputConfig input_config, bool temperature_mode) {
  // CFG register format (14 bits, left-aligned in 16-bit transfer):
  // Bit 13: CFG (1 = overwrite config)
  // Bits 12-10: INCC (input configuration)
  // Bits 9-7: INx (channel selection)
  // Bit 6: BW (bandwidth)
  // Bits 5-3: REF (reference selection)
  // Bits 2-1: SEQ (sequencer)
  // Bit 0: RB (readback enable, 0=enabled, 1=disabled)

  uint16_t cfg = 0;
  cfg |= 1 << 13;  // CFG = 1, overwrite configuration

  if (temperature_mode) {
    cfg |= AD7699_INCC_TEMP_SENSOR << 10;
    cfg |= (channel & 0b111) << 7;
    cfg |= static_cast<uint16_t>(this->bandwidth_) << 6;
    cfg |= AD7699_REF_INTERNAL_TEMP_ON << 3;
  } else {
    cfg |= (input_config & 0b111) << 10;
    cfg |= (channel & 0b111) << 7;
    cfg |= static_cast<uint16_t>(this->bandwidth_) << 6;
    cfg |= (this->reference_ & 0b111) << 3;
  }

  cfg |= AD7699_SEQ_DISABLE << 1;
  cfg |= (this->config_readback_ ? 0 : 1);  // RB: 0=readback enabled

  // Shift left by 2 to align 14-bit config in 16-bit transfer
  cfg <<= 2;

  return cfg;
}

float AD7699::request_measurement(AD7699Multiplexer channel, AD7699InputConfig input_config, bool temperature_mode) {
  uint16_t config = this->build_config_(channel, input_config, temperature_mode);
  uint16_t raw_result;

  // AD7699 uses pipelined operation:
  // - Transfer N writes config for conversion N+1 and reads result from conversion N-1
  // - Need 2 transfers to get valid result for desired config

  // First transfer: write config (result is stale)
  this->enable();
  if (this->config_readback_) {
    uint8_t data[4] = {
        static_cast<uint8_t>((config >> 8) & 0xFF),
        static_cast<uint8_t>(config & 0xFF),
        0x00,
        0x00,
    };
    this->transfer_array(data, 4);
  } else {
    uint8_t data[2] = {
        static_cast<uint8_t>((config >> 8) & 0xFF),
        static_cast<uint8_t>(config & 0xFF),
    };
    this->transfer_array(data, 2);
  }
  this->disable();

  // Second transfer: result still from previous config
  this->enable();
  if (this->config_readback_) {
    uint8_t data[4] = {
        static_cast<uint8_t>((config >> 8) & 0xFF),
        static_cast<uint8_t>(config & 0xFF),
        0x00,
        0x00,
    };
    this->transfer_array(data, 4);
  } else {
    uint8_t data[2] = {
        static_cast<uint8_t>((config >> 8) & 0xFF),
        static_cast<uint8_t>(config & 0xFF),
    };
    this->transfer_array(data, 2);
  }
  this->disable();

  // Third transfer: read valid result
  this->enable();
  if (this->config_readback_) {
    uint8_t data[4] = {
        static_cast<uint8_t>((config >> 8) & 0xFF),
        static_cast<uint8_t>(config & 0xFF),
        0x00,
        0x00,
    };
    this->transfer_array(data, 4);
    raw_result = (static_cast<uint16_t>(data[0]) << 8) | data[1];
  } else {
    uint8_t data[2] = {
        static_cast<uint8_t>((config >> 8) & 0xFF),
        static_cast<uint8_t>(config & 0xFF),
    };
    this->transfer_array(data, 2);
    raw_result = (static_cast<uint16_t>(data[0]) << 8) | data[1];
  }
  this->disable();

  // Convert raw value to voltage or temperature
  if (temperature_mode) {
    // Temperature sensor: ~283mV at 25°C, 1mV/°C, using internal 4.096V reference
    float voltage = (raw_result / 65536.0f) * 4.096f;
    float temp_mv = voltage * 1000.0f;
    float temperature = ((temp_mv - 283.0f) / 1.0f) + 25.0f;
    ESP_LOGD(TAG, "Temperature: raw=0x%04X, %.2f°C", raw_result, temperature);
    return temperature;
  }

  float voltage;
  if (input_config == AD7699_INCC_BIPOLAR_DIFF_PAIRS || input_config == AD7699_INCC_BIPOLAR_COM) {
    // Bipolar mode: interpret as signed (two's complement)
    auto signed_result = static_cast<int16_t>(raw_result);
    voltage = (signed_result / 32768.0f) * this->vref_;
  } else {
    // Unipolar mode: straight binary
    voltage = (raw_result / 65536.0f) * this->vref_;
  }

  ESP_LOGD(TAG, "Channel IN%d: raw=0x%04X, %.6fV", channel, raw_result, voltage);
  return voltage;
}

}  // namespace ad7699
}  // namespace esphome
