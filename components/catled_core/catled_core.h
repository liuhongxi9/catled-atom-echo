#pragma once

#include "esphome/core/component.h"
#include "esphome/components/light/light_state.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"

namespace esphome {
namespace catled_core {

enum Scene : uint8_t { SCENE_RAINBOW = 0, SCENE_RED, SCENE_GREEN, SCENE_YELLOW };

class CatledCoreComponent : public Component {
 public:
  // 输入：灯带 / 传感器指针（由 yaml 注入）
  void set_strip1(light::LightState *s) { strip1_ = s; }
  void set_strip2(light::LightState *s) { strip2_ = s; }
  void set_touch1(binary_sensor::BinarySensor *b) { touch1_ = b; }
  void set_touch2(binary_sensor::BinarySensor *b) { touch2_ = b; }
  void set_hall1(binary_sensor::BinarySensor *b) { hall1_ = b; }
  void set_hall2(binary_sensor::BinarySensor *b) { hall2_ = b; }
  void set_voice(sensor::Sensor *s) { voice_ = s; }

  // 输出：监控状态（由 yaml 注入，组件内 publish）
  void set_out_scene(text_sensor::TextSensor *s) { out_scene_ = s; }
  void set_out_playing(binary_sensor::BinarySensor *b) { out_playing_ = b; }
  void set_out_play_seq(sensor::Sensor *s) { out_play_seq_ = s; }
  void set_out_voice_db(sensor::Sensor *s) { out_voice_db_ = s; }
  void set_out_target_brightness(sensor::Sensor *s) { out_target_bri_ = s; }
  void set_out_smoothed_brightness(sensor::Sensor *s) { out_smooth_bri_ = s; }
  void set_out_wifi_clients(sensor::Sensor *s) { out_wifi_clients_ = s; }
  void set_out_count(sensor::Sensor *s, int idx) { out_count_[idx] = s; }   // 0..3: t1,t2,h1,h2
  void set_out_age(sensor::Sensor *s, int idx) { out_age_[idx] = s; }       // 0..3

  // 给网页 / 播放器调用
  void toggle_play();          // 播放测试 / 双触摸：翻转 playing
  void notify_song_ended();    // Mac 播放器播完回调：playing=false

  float get_setup_priority() const override { return setup_priority::LATE; }
  void setup() override;
  void loop() override;

 protected:
  void apply_scene_to(light::LightState *s, Scene sc, float brightness);
  void publish_monitoring(uint32_t now);
  void heartbeat(uint32_t now);
  const char *scene_name(Scene sc) const;

  // 输入
  light::LightState *strip1_{nullptr};
  light::LightState *strip2_{nullptr};
  binary_sensor::BinarySensor *touch1_{nullptr};
  binary_sensor::BinarySensor *touch2_{nullptr};
  binary_sensor::BinarySensor *hall1_{nullptr};
  binary_sensor::BinarySensor *hall2_{nullptr};
  sensor::Sensor *voice_{nullptr};

  // 输出
  text_sensor::TextSensor *out_scene_{nullptr};
  binary_sensor::BinarySensor *out_playing_{nullptr};
  sensor::Sensor *out_play_seq_{nullptr};
  sensor::Sensor *out_voice_db_{nullptr};
  sensor::Sensor *out_target_bri_{nullptr};
  sensor::Sensor *out_smooth_bri_{nullptr};
  sensor::Sensor *out_wifi_clients_{nullptr};
  sensor::Sensor *out_count_[4]{nullptr, nullptr, nullptr, nullptr};
  sensor::Sensor *out_age_[4]{nullptr, nullptr, nullptr, nullptr};

  // 状态
  bool last_t1_{false}, last_t2_{false}, last_h1_{false}, last_h2_{false};
  bool pending_t1_{false}, pending_t2_{false};
  uint32_t t1_edge_ms_{0}, t2_edge_ms_{0};
  uint32_t cooldown_until_ms_{0};
  bool playing_{false};
  uint32_t play_seq_{0};

  uint32_t count_[4]{0, 0, 0, 0};           // t1,t2,h1,h2
  uint32_t last_ms_[4]{0, 0, 0, 0};

  // 霍尔防抖
  bool committed_h1_{false}, committed_h2_{false};
  bool cand_h1_{false}, cand_h2_{false};
  uint32_t cand_since_ms_{0};

  Scene scene_{SCENE_RAINBOW};
  float smoothed_bri_{0.20f};

  uint32_t last_tick_ms_{0};
  uint32_t last_control_ms_{0};
  uint32_t last_monitor_ms_{0};
  uint32_t last_hb_ms_{0};
  uint32_t boot_ms_{0};
};

extern CatledCoreComponent *global_catled_core;  // 供 catled_web 调用

}  // namespace catled_core
}  // namespace esphome
