#pragma once

#include "esphome/core/component.h"
#include "esphome/core/helpers.h"

#include "esphome/components/sensor/sensor.h"
#include "esphome/components/voltage_sampler/voltage_sampler.h"

#include "../ad7699.h"

namespace esphome {
namespace ad7699 {

class AD7699Sensor : public PollingComponent,
                     public sensor::Sensor,
                     public voltage_sampler::VoltageSampler,
                     public Parented<AD7699> {
 public:
  void update() override;

  void set_channel(AD7699Multiplexer channel) { this->channel_ = channel; }
  void set_input_config(AD7699InputConfig input_config) { this->input_config_ = input_config; }
  void set_temperature_mode(bool temp) { this->temperature_mode_ = temp; }

  float sample() override;

  void dump_config() override;

 protected:
  AD7699Multiplexer channel_{AD7699_MULTIPLEXER_IN0};
  AD7699InputConfig input_config_{AD7699_INCC_UNIPOLAR_GND};
  bool temperature_mode_{false};
};

}  // namespace ad7699
}  // namespace esphome
