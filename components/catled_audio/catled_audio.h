#pragma once

#ifdef USE_ESP32

#include "esphome/core/component.h"
#include "esphome/components/microphone/microphone_source.h"
#include "esphome/components/sensor/sensor.h"

#include <atomic>
#include <vector>

namespace esphome {
namespace catled_audio {

// 人声 300–3400Hz 带通电平：对 PDM 麦克风流做高通 300Hz + 低通 3400Hz 级联双二阶滤波，
// 再计算带内 RMS，输出 dB 与 归一化 0..1（供亮度映射）。
class CatledAudioComponent : public Component {
 public:
  void set_microphone_source(microphone::MicrophoneSource *s) { mic_ = s; }
  void set_voice_db_sensor(sensor::Sensor *s) { db_sensor_ = s; }
  void set_voice_norm_sensor(sensor::Sensor *s) { norm_sensor_ = s; }
  void set_measurement_duration_ms(uint32_t m) { window_ms_ = m; }

  float get_setup_priority() const override { return setup_priority::AFTER_CONNECTION; }
  void setup() override;
  void loop() override;
  void dump_config() override;

 protected:
  void compute_biquad_(float sample_rate);
  float process_sample_(float x);

  microphone::MicrophoneSource *mic_{nullptr};
  sensor::Sensor *db_sensor_{nullptr};
  sensor::Sensor *norm_sensor_{nullptr};
  uint32_t window_ms_{200};

  // 单生产者(回调) 单消费者(loop) 环形缓冲
  static const uint32_t RING_SAMPLES = 16384;
  std::vector<int16_t> ring_;
  std::atomic<uint32_t> head_{0};  // 写位置
  std::atomic<uint32_t> tail_{0};  // 读位置

  // 高通 300Hz
  float hp_b0_{0}, hp_b1_{0}, hp_b2_{0}, hp_a1_{0}, hp_a2_{0};
  float hp_x1_{0}, hp_x2_{0}, hp_y1_{0}, hp_y2_{0};
  // 低通 3400Hz
  float lp_b0_{0}, lp_b1_{0}, lp_b2_{0}, lp_a1_{0}, lp_a2_{0};
  float lp_x1_{0}, lp_x2_{0}, lp_y1_{0}, lp_y2_{0};

  uint64_t sq_sum_{0};
  uint32_t sample_count_{0};
  uint32_t samples_per_window_{3200};
  float sample_rate_{16000};
};

}  // namespace catled_audio
}  // namespace esphome

#endif
