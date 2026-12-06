#include "catled_core.h"

#include <cmath>

#include "esphome/core/log.h"
#include "esphome/core/application.h"

#ifdef USE_ESP32
#include "esp_wifi.h"
#endif

namespace esphome {
namespace catled_core {

static const char *const TAG = "catled_core";

CatledCoreComponent *global_catled_core = nullptr;

// 可调参数（与需求文档对齐）
static const uint32_t TICK_MS = 50;            // 主循环节拍
static const uint32_t HALL_DEBOUNCE_MS = 300;  // 霍尔稳定 300ms 才切场景（D4）
static const uint32_t DOUBLE_TOUCH_WINDOW_MS = 300;  // 双触摸窗口（D21）
static const uint32_t COOLDOWN_MS = 800;       // 双触摸后冷却（D15）
static const uint32_t CONTROL_MS = 100;        // 亮度/颜色刷新间隔
static const uint32_t MONITOR_MS = 1000;       // 监控发布间隔
static const float BRI_FLOOR = 0.20f;          // 安静保底 20%（D7）
static const float BRI_CEIL = 1.00f;           // 最大 100%
static const float SMOOTH_ALPHA = 0.15f;       // 亮度平滑系数（越小越慢）

const char *CatledCoreComponent::scene_name(Scene sc) const {
  switch (sc) {
    case SCENE_RED: return "RED";
    case SCENE_GREEN: return "GREEN";
    case SCENE_YELLOW: return "YELLOW";
    default: return "RAINBOW";
  }
}

void CatledCoreComponent::setup() {
  global_catled_core = this;
  boot_ms_ = millis();
  // 初始上次触发时间 = 开机时刻，避免首帧 age 爆大
  for (int i = 0; i < 4; i++) last_ms_[i] = boot_ms_;
  ESP_LOGI(TAG, "setup done, scene=RAINBOW, playing=OFF");
}

void CatledCoreComponent::toggle_play() {
  playing_ = !playing_;
  play_seq_++;
  if (out_playing_) out_playing_->publish_state(playing_);
  if (out_play_seq_) out_play_seq_->publish_state((float) play_seq_);
  ESP_LOGI(TAG, "play toggled -> %s (seq=%u)", playing_ ? "ON" : "OFF", play_seq_);
}

void CatledCoreComponent::notify_song_ended() {
  if (playing_) {
    playing_ = false;
    play_seq_++;
    if (out_playing_) out_playing_->publish_state(false);
    if (out_play_seq_) out_play_seq_->publish_state((float) play_seq_);
    ESP_LOGI(TAG, "song ended -> playing OFF (seq=%u)", play_seq_);
  }
}

void CatledCoreComponent::apply_scene_to(light::LightState *s, Scene sc, float brightness) {
  if (s == nullptr || !s->current_values.is_on()) return;  // 关灯不驱动（D12）
  auto call = s->turn_on();
  call.set_brightness(brightness);
  if (sc == SCENE_RAINBOW) {
    call.set_effect("rainbow");  // 保持流动（D17）
  } else {
    call.set_effect("None");
    float r = 0, g = 0, b = 0;
    switch (sc) {
      case SCENE_RED: r = 1.0f; break;
      case SCENE_GREEN: g = 1.0f; break;
      case SCENE_YELLOW: r = 1.0f; g = 1.0f; break;
      default: break;
    }
    call.set_rgb(r, g, b);
  }
  call.perform();
}

void CatledCoreComponent::publish_monitoring(uint32_t now) {
  if (out_scene_) out_scene_->publish_state(std::string(scene_name(scene_)));
  // 距上次触发秒数
  for (int i = 0; i < 4; i++) {
    if (out_age_[i]) {
      float age = (now - last_ms_[i]) / 1000.0f;
      out_age_[i]->publish_state(age);
    }
    if (out_count_[i]) out_count_[i]->publish_state((float) count_[i]);
  }
  if (out_wifi_clients_) {
#ifdef USE_ESP32
    wifi_sta_list_t list;
    int n = 0;
    if (esp_wifi_ap_get_sta_list(&list) == ESP_OK) n = list.num;
    out_wifi_clients_->publish_state((float) n);
#endif
  }
}

void CatledCoreComponent::heartbeat(uint32_t now) {
  float up = (now - boot_ms_) / 1000.0f;
  bool s1 = strip1_ && strip1_->current_values.is_on();
  bool s2 = strip2_ && strip2_->current_values.is_on();
  // 心跳降为 DEBUG：生产（logger=INFO）不刷屏，需要时把 logger level 调 DEBUG 即可见
  ESP_LOGD(TAG,
           "[STAT] up=%.1fs scene=%s s1=%d s2=%d bri=%.2f t1=%d(%u,%.0fs) t2=%d(%u,%.0fs) "
           "h1=%d(%u,%.0fs) h2=%d(%u,%.0fs) playing=%d seq=%u",
           up, scene_name(scene_), s1, s2, smoothed_bri_,
           touch1_ ? (int) touch1_->state : 0, count_[0], (now - last_ms_[0]) / 1000.0f,
           touch2_ ? (int) touch2_->state : 0, count_[1], (now - last_ms_[1]) / 1000.0f,
           hall1_ ? (int) hall1_->state : 0, count_[2], (now - last_ms_[2]) / 1000.0f,
           hall2_ ? (int) hall2_->state : 0, count_[3], (now - last_ms_[3]) / 1000.0f,
           (int) playing_, play_seq_);
}

void CatledCoreComponent::loop() {
  uint32_t now = millis();
  if (now - last_tick_ms_ < TICK_MS) return;
  last_tick_ms_ = now;

  // ---- 1. 读取输入 + 边沿检测（计数 / 时间戳）----
  bool t1 = touch1_ && touch1_->state;
  bool t2 = touch2_ && touch2_->state;
  bool h1 = hall1_ && hall1_->state;
  bool h2 = hall2_ && hall2_->state;

  if (t1 && !last_t1_) { pending_t1_ = true; t1_edge_ms_ = now; count_[0]++; last_ms_[0] = now; }
  if (t2 && !last_t2_) { pending_t2_ = true; t2_edge_ms_ = now; count_[1]++; last_ms_[1] = now; }
  if (h1 && !last_h1_) { count_[2]++; last_ms_[2] = now; }
  if (h2 && !last_h2_) { count_[3]++; last_ms_[3] = now; }
  last_t1_ = t1; last_t2_ = t2; last_h1_ = h1; last_h2_ = h2;

  // ---- 2. 双触摸 / 单触摸 解算 ----
  bool in_cooldown = (now < cooldown_until_ms_);
  if (pending_t1_ && pending_t2_) {
    uint32_t dt = (t1_edge_ms_ > t2_edge_ms_) ? (t1_edge_ms_ - t2_edge_ms_) : (t2_edge_ms_ - t1_edge_ms_);
    if (dt <= DOUBLE_TOUCH_WINDOW_MS) {
      pending_t1_ = pending_t2_ = false;
      if (!in_cooldown) {
        toggle_play();
        cooldown_until_ms_ = now + COOLDOWN_MS;
      }
    }
  }
  if (pending_t1_ && (now - t1_edge_ms_) > DOUBLE_TOUCH_WINDOW_MS && !in_cooldown) {
    pending_t1_ = false;
    if (strip1_) {
      if (strip1_->current_values.is_on()) strip1_->turn_off().perform();
      else strip1_->turn_on().perform();
    }
  }
  if (pending_t2_ && (now - t2_edge_ms_) > DOUBLE_TOUCH_WINDOW_MS && !in_cooldown) {
    pending_t2_ = false;
    if (strip2_) {
      if (strip2_->current_values.is_on()) strip2_->turn_off().perform();
      else strip2_->turn_on().perform();
    }
  }

  // ---- 3. 霍尔 300ms 防抖 → 场景 ----
  if (h1 != cand_h1_ || h2 != cand_h2_) {
    cand_h1_ = h1; cand_h2_ = h2; cand_since_ms_ = now;
  }
  if ((cand_h1_ != committed_h1_ || cand_h2_ != committed_h2_) &&
      (now - cand_since_ms_) >= HALL_DEBOUNCE_MS) {
    committed_h1_ = cand_h1_; committed_h2_ = cand_h2_;
    Scene new_scene;
    if (committed_h1_ && committed_h2_) new_scene = SCENE_YELLOW;
    else if (committed_h1_) new_scene = SCENE_RED;
    else if (committed_h2_) new_scene = SCENE_GREEN;
    else new_scene = SCENE_RAINBOW;
    if (new_scene != scene_) {
      scene_ = new_scene;
      if (out_scene_) out_scene_->publish_state(std::string(scene_name(scene_)));
      ESP_LOGI(TAG, "scene -> %s", scene_name(scene_));
    }
  }

  // ---- 4. 每 100ms：人声 → 亮度映射 + 平滑 + 驱动灯带 ----
  if (now - last_control_ms_ >= CONTROL_MS) {
    last_control_ms_ = now;
    // 人声归一化电平 0..1（catled_audio 提供；缺失则按保底）
    float voice_norm = 0.0f;
    if (voice_) voice_norm = voice_->state;
    if (!std::isfinite(voice_norm) || voice_norm < 0) voice_norm = 0;  // 首帧前 sensor 为 NaN
    if (voice_norm > 1) voice_norm = 1;
    float target = BRI_FLOOR + (BRI_CEIL - BRI_FLOOR) * voice_norm;
    if (!std::isfinite(target)) target = smoothed_bri_;
    smoothed_bri_ += SMOOTH_ALPHA * (target - smoothed_bri_);
    if (!std::isfinite(smoothed_bri_)) smoothed_bri_ = target;  // 防止 NaN 污染 sticky

    if (out_target_bri_) out_target_bri_->publish_state(target);
    if (out_smooth_bri_) out_smooth_bri_->publish_state(smoothed_bri_);

    apply_scene_to(strip1_, scene_, smoothed_bri_);
    apply_scene_to(strip2_, scene_, smoothed_bri_);
  }

  // ---- 5. 每 1s：发布监控 + 心跳 ----
  if (now - last_monitor_ms_ >= MONITOR_MS) {
    last_monitor_ms_ = now;
    publish_monitoring(now);
  }
  if (now - last_hb_ms_ >= 1000) {
    last_hb_ms_ = now;
    heartbeat(now);
  }
}

}  // namespace catled_core
}  // namespace esphome
