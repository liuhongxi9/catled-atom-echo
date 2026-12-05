#pragma once

#include "esphome/core/component.h"
#include "esphome/components/web_server_base/web_server_base.h"

namespace esphome {
namespace catled_web {

/// 在 ESPHome 自带网页服务器的根路径上提供自定义控制页面。
class CatledWebComponent : public Component, public AsyncWebHandler {
 public:
  // 必须早于 WebServer（WIFI - 1）注册，才能先接管 "/" 路径
  float get_setup_priority() const override { return setup_priority::WIFI; }

  void setup() override;
  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;
};

}  // namespace catled_web
}  // namespace esphome
