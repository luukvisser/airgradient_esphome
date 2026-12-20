#pragma once
#include "esphome/components/update/update_entity.h"
#include "esphome/core/application.h"
#include "esphome/core/component.h"
namespace esphome::sim {
// Reports the installed version as the newest one.
class SimUpdate : public update::UpdateEntity, public Component {
 public:
  void setup() override {
    this->update_info_.title = "AirGradient ONE";
    this->update_info_.current_version = ESPHOME_PROJECT_VERSION;
    this->update_info_.latest_version = ESPHOME_PROJECT_VERSION;
    this->state_ = update::UPDATE_STATE_NO_UPDATE;
    this->publish_state();
  }
  void perform(bool force) override {}
  void check() override {}
};
}  // namespace esphome::sim
