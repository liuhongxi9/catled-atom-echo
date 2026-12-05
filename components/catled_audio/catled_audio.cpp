#include "catled_audio.h"

#ifdef USE_ESP32

#include "esphome/core/log.h"

#include <cmath>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace esphome {
namespace catled_audio {

static const char *const TAG = "catled_audio";

// 带通范围（D6：300–3400Hz）
static const float HP_HZ = 300.0f;
static const float LP_HZ = 3400.0f;
static const float Q_BUTTER = 0.7071f;  // Butterworth

// 归一化映射：dB 低于 floor → 0，高于 ceil → 1（实测后可调）
// 实测：安静底噪约 -82dB，臂距歌曲约 -47dB。FLOOR 取 -58（留 24dB 降噪余量），
// CEIL 取 -12；正常语音/歌曲落在 -45~-25dB → 亮度约 35%~75%。
static const float DB_FLOOR = -58.0f;
static const float DB_CEIL = -12.0f;

static const float MAX_SAMPLE = 32768.0f;

void CatledAudioComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "CatledAudio: bandpass %.0f-%.0fHz, window %ums, sr=%.0f", HP_HZ, LP_HZ, window_ms_,
                sample_rate_);
}

void CatledAudioComponent::compute_biquad_(float fs) {
  auto design = [fs](float f0, bool highpass, float &b0, float &b1, float &b2, float &a1, float &a2) {
    double w0 = 2.0 * M_PI * f0 / fs;
    double cw = cos(w0);
    double sw = sin(w0);
    double alpha = sw / (2.0 * Q_BUTTER);
    double a0 = 1.0 + alpha;
    if (highpass) {
      b0 = (float) ((1.0 + cw) / 2.0 / a0);
      b1 = (float) (-(1.0 + cw) / a0);
      b2 = (float) ((1.0 + cw) / 2.0 / a0);
    } else {
      b0 = (float) ((1.0 - cw) / 2.0 / a0);
      b1 = (float) ((1.0 - cw) / a0);
      b2 = (float) ((1.0 - cw) / 2.0 / a0);
    }
    a1 = (float) (-2.0 * cw / a0);
    a2 = (float) ((1.0 - alpha) / a0);
  };
  design(HP_HZ, true, hp_b0_, hp_b1_, hp_b2_, hp_a1_, hp_a2_);
  design(LP_HZ, false, lp_b0_, lp_b1_, lp_b2_, lp_a1_, lp_a2_);
}

float CatledAudioComponent::process_sample_(float x) {
  // 高通
  float yh = hp_b0_ * x + hp_b1_ * hp_x1_ + hp_b2_ * hp_x2_ - hp_a1_ * hp_y1_ - hp_a2_ * hp_y2_;
  hp_x2_ = hp_x1_; hp_x1_ = x; hp_y2_ = hp_y1_; hp_y1_ = yh;
  // 低通
  float y = lp_b0_ * yh + lp_b1_ * lp_x1_ + lp_b2_ * lp_x2_ - lp_a1_ * lp_y1_ - lp_a2_ * lp_y2_;
  lp_x2_ = lp_x1_; lp_x1_ = yh; lp_y2_ = lp_y1_; lp_y1_ = y;
  return y;
}

void CatledAudioComponent::setup() {
  ring_.resize(RING_SAMPLES, 0);

  if (mic_ != nullptr) {
    sample_rate_ = (float) mic_->get_audio_stream_info().get_sample_rate();
    if (sample_rate_ < 8000) sample_rate_ = 16000;  // 兜底
    samples_per_window_ = mic_->get_audio_stream_info().ms_to_samples(window_ms_);
    if (samples_per_window_ == 0) samples_per_window_ = (uint32_t) (sample_rate_ * window_ms_ / 1000);
    compute_biquad_(sample_rate_);

    mic_->add_data_callback([this](const microphone::AudioCapture &capture) {
      const uint8_t *bytes = capture.data.data();
      size_t n_bytes = capture.data.size();
      size_t n = n_bytes / 2;
      uint32_t w = head_.load(std::memory_order_relaxed);
      for (size_t i = 0; i < n; i++) {
        int16_t v;
        std::memcpy(&v, bytes + i * 2, 2);
        ring_[w % RING_SAMPLES] = v;
        w++;
      }
      head_.store(w, std::memory_order_release);
    });

    if (!mic_->is_passive()) {
      mic_->start();
    }
  }
  ESP_LOGI(TAG, "setup sr=%.0f window_samples=%u", sample_rate_, samples_per_window_);
}

void CatledAudioComponent::loop() {
  uint32_t head = head_.load(std::memory_order_acquire);
  uint32_t tail = tail_.load(std::memory_order_relaxed);
  while (tail != head) {
    int16_t v = ring_[tail % RING_SAMPLES];
    tail++;
    float y = process_sample_((float) v);
    sq_sum_ += (uint64_t) ((double) y * (double) y);
    sample_count_++;
    if (sample_count_ >= samples_per_window_) {
      double mean_sq = (double) sq_sum_ / (double) sample_count_;
      double rms = sqrt(mean_sq);
      float rms_norm = (float) (rms / MAX_SAMPLE);
      float db;
      if (rms_norm > 0) {
        db = 20.0f * log10f(rms_norm);
      } else {
        db = DB_FLOOR;
      }
      float norm = (db - DB_FLOOR) / (DB_CEIL - DB_FLOOR);
      if (norm < 0) norm = 0;
      if (norm > 1) norm = 1;
      if (db_sensor_) db_sensor_->publish_state(db);
      if (norm_sensor_) norm_sensor_->publish_state(norm);
      sq_sum_ = 0;
      sample_count_ = 0;
    }
  }
  tail_.store(tail, std::memory_order_release);
}

}  // namespace catled_audio
}  // namespace esphome

#endif
