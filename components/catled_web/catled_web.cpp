#include "catled_web.h"

#include "index_html.h"
#include "esphome/components/catled_core/catled_core.h"

#include "esphome/core/log.h"

namespace esphome {
namespace catled_web {

static const char *const TAG = "catled_web";

static bool url_eq_(AsyncWebServerRequest *request, const char *path) {
  char url_buf[AsyncWebServerRequest::URL_BUF_SIZE];
  return request->url_to(url_buf) == path;
}

void CatledWebComponent::setup() {
  auto *base = web_server_base::global_web_server_base;
  if (base != nullptr) {
    base->add_handler(this);
  }
}

bool CatledWebComponent::canHandle(AsyncWebServerRequest *request) const {
  if (request->method() == HTTP_GET && url_eq_(request, "/")) {
    return true;
  }
  if (request->method() == HTTP_POST &&
      (url_eq_(request, "/api/play_toggle") || url_eq_(request, "/api/play_end"))) {
    return true;
  }
  return false;
}

void CatledWebComponent::handleRequest(AsyncWebServerRequest *request) {
  if (request->method() == HTTP_GET) {
    request->send(request->beginResponse(200, "text/html; charset=utf-8", INDEX_HTML));
    return;
  }
  // POST 端点：播放控制（与双触摸同路径）
  if (url_eq_(request, "/api/play_toggle")) {
    if (catled_core::global_catled_core != nullptr) {
      catled_core::global_catled_core->toggle_play();
    }
    request->send(200, "text/plain", "ok");
    return;
  }
  if (url_eq_(request, "/api/play_end")) {
    if (catled_core::global_catled_core != nullptr) {
      catled_core::global_catled_core->notify_song_ended();
    }
    request->send(200, "text/plain", "ok");
    return;
  }
  request->send(404, "text/plain", "not found");
}

}  // namespace catled_web
}  // namespace esphome
