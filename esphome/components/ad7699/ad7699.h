#pragma once

#include "esphome/core/component.h"
#include "esphome/components/spi/spi.h"

namespace esphome {
namespace ad7699 {

/// AD7699 input channel selection (INx bits)
enum AD7699Multiplexer : uint8_t {
  AD7699_MULTIPLEXER_IN0 = 0b000,
  AD7699_MULTIPLEXER_IN1 = 0b001,
  AD7699_MULTIPLEXER_IN2 = 0b010,
  AD7699_MULTIPLEXER_IN3 = 0b011,
  AD7699_MULTIPLEXER_IN4 = 0b100,
  AD7699_MULTIPLEXER_IN5 = 0b101,
  AD7699_MULTIPLEXER_IN6 = 0b110,
  AD7699_MULTIPLEXER_IN7 = 0b111,
};

/// AD7699 input configuration (INCC bits)
enum AD7699InputConfig : uint8_t {
  AD7699_INCC_BIPOLAR_DIFF_PAIRS = 0b000,   // Bipolar differential pairs
  AD7699_INCC_BIPOLAR_COM = 0b010,          // Bipolar, INx referenced to COM
  AD7699_INCC_TEMP_SENSOR = 0b011,          // Temperature sensor
  AD7699_INCC_UNIPOLAR_DIFF_PAIRS = 0b100,  // Unipolar differential pairs
  AD7699_INCC_UNIPOLAR_COM_GND = 0b110,     // Unipolar, INx referenced to COM = GND
  AD7699_INCC_UNIPOLAR_GND = 0b111,         // Unipolar, INx referenced to GND
};

/// AD7699 input bandwidth selection (BW bit)
enum AD7699Bandwidth : uint8_t {
  AD7699_BW_QUARTER = 0,  // 1/4 bandwidth
  AD7699_BW_FULL = 1,     // Full bandwidth
};

/// AD7699 reference selection (REF bits)
enum AD7699Reference : uint8_t {
  AD7699_REF_INTERNAL_TEMP_ON = 0b001,      // Internal 4.096V, temp sensor enabled
  AD7699_REF_EXTERNAL_TEMP_ON = 0b010,      // External reference, temp sensor enabled
  AD7699_REF_EXTERNAL_BUF_TEMP_ON = 0b011,  // External buffered, temp sensor enabled
  AD7699_REF_EXTERNAL = 0b110,              // External reference
  AD7699_REF_EXTERNAL_BUFFERED = 0b111,     // External buffered reference
};

/// AD7699 sequencer mode (SEQ bits)
enum AD7699Sequencer : uint8_t {
  AD7699_SEQ_DISABLE = 0b00,       // Sequencer disabled
  AD7699_SEQ_UPDATE = 0b01,        // Update sequencer configuration
  AD7699_SEQ_SCAN_TEMP = 0b10,     // Scan with temperature
  AD7699_SEQ_SCAN_NO_TEMP = 0b11,  // Scan without temperature
};

/// AD7699 16-bit 8-channel SAR ADC component
///
/// Uses SPI Mode 0 (CPOL=0, CPHA=0), MSB first
/// CNV pin functions as CS - rising edge starts conversion
class AD7699 : public Component,
               public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_LOW, spi::CLOCK_PHASE_LEADING,
                                     spi::DATA_RATE_4MHZ> {
 public:
  void setup() override;
  void dump_config() override;

  /// Request a measurement from the specified channel
  /// @param channel Input channel (IN0-IN7)
  /// @param input_config Input configuration mode
  /// @param temperature_mode If true, read temperature sensor instead
  /// @return Voltage in V or temperature in °C
  float request_measurement(AD7699Multiplexer channel, AD7699InputConfig input_config, bool temperature_mode);

  void set_bandwidth(AD7699Bandwidth bandwidth) { this->bandwidth_ = bandwidth; }
  void set_reference(AD7699Reference reference) { this->reference_ = reference; }
  void set_config_readback(bool readback) { this->config_readback_ = readback; }
  void set_reference_voltage(float vref) { this->vref_ = vref; }

 protected:
  /// Build the 14-bit configuration register value
  uint16_t build_config_(AD7699Multiplexer channel, AD7699InputConfig input_config, bool temperature_mode);

  AD7699Bandwidth bandwidth_{AD7699_BW_FULL};
  AD7699Reference reference_{AD7699_REF_EXTERNAL};
  bool config_readback_{true};
  float vref_{5.0f};
};

}  // namespace ad7699
}  // namespace esphome
