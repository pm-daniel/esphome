#pragma once

#include "esphome/core/component.h"
#include "esphome/components/spi/spi.h"

namespace esphome {
namespace ad7699 {

enum AD7699Multiplexer {
  AD7699_MULTIPLEXER_IN0 = 0b000,
  AD7699_MULTIPLEXER_IN1 = 0b001,
  AD7699_MULTIPLEXER_IN2 = 0b010,
  AD7699_MULTIPLEXER_IN3 = 0b011,
  AD7699_MULTIPLEXER_IN4 = 0b100,
  AD7699_MULTIPLEXER_IN5 = 0b101,
  AD7699_MULTIPLEXER_IN6 = 0b110,
  AD7699_MULTIPLEXER_IN7 = 0b111,
};

enum AD7699InputConfig {
  AD7699_INCC_BIPOLAR_DIFF_PAIRS = 0b000,
  AD7699_INCC_BIPOLAR_COM = 0b010,
  AD7699_INCC_TEMP_SENSOR = 0b011,
  AD7699_INCC_UNIPOLAR_DIFF_PAIRS = 0b100,
  AD7699_INCC_UNIPOLAR_COM_GND = 0b110,
  AD7699_INCC_UNIPOLAR_GND = 0b111,
};

enum AD7699Bandwidth {
  AD7699_BW_QUARTER = 0,
  AD7699_BW_FULL = 1,
};

enum AD7699Reference {
  AD7699_REF_INTERNAL_TEMP_ON = 0b001,
  AD7699_REF_EXTERNAL_TEMP_ON = 0b010,
  AD7699_REF_EXTERNAL_BUF_TEMP_ON = 0b011,
  AD7699_REF_EXTERNAL = 0b110,
  AD7699_REF_EXTERNAL_BUFFERED = 0b111,
};

enum AD7699Sequencer {
  AD7699_SEQ_DISABLE = 0b00,
  AD7699_SEQ_UPDATE = 0b01,
  AD7699_SEQ_SCAN_TEMP = 0b10,
  AD7699_SEQ_SCAN_NO_TEMP = 0b11,
};

// AD7699 uses SPI Mode 0 (CPOL=0, CPHA=0)
// CNV pin acts as CS but active LOW for SPI, rising edge starts conversion
// Using 4MHz clock (datasheet supports up to ~50MHz)
class AD7699 : public Component,
               public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_LOW, spi::CLOCK_PHASE_LEADING,
                                     spi::DATA_RATE_4MHZ> {
 public:
  AD7699() = default;
  void setup() override;
  void dump_config() override;

  float request_measurement(AD7699Multiplexer channel, AD7699InputConfig input_config, bool temperature_mode);

  void set_bandwidth(AD7699Bandwidth bandwidth) { this->bandwidth_ = bandwidth; }
  void set_reference(AD7699Reference reference) { this->reference_ = reference; }
  void set_config_readback(bool readback) { this->config_readback_ = readback; }
  void set_reference_voltage(float vref) { this->vref_ = vref; }

 protected:
  uint16_t build_config_(AD7699Multiplexer channel, AD7699InputConfig input_config, bool temperature_mode);

  uint16_t config_{0};
  AD7699Bandwidth bandwidth_{AD7699_BW_FULL};
  AD7699Reference reference_{AD7699_REF_EXTERNAL};
  bool config_readback_{true};
  float vref_{5.0f};
};

}  // namespace ad7699
}  // namespace esphome
