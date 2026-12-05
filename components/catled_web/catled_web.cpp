#include "catled_web.h"

#include "index_html.h"

namespace esphome {
namespace catled_web {

void CatledWebComponent::setup() {
  auto *base = web_server_base::global_web_server_base;
  if (base != nullptr) {
    base->add_handler(this);
  }
}

bool CatledWebComponent::canHandle(AsyncWebServerRequest *request) const {
  if (request->method() != HTTP_GET) {
    return false;
  }
  char url_buf[AsyncWebServerRequest::URL_BUF_SIZE];
  return request->url_to(url_buf) == "/";
}

void CatledWebComponent::handleRequest(AsyncWebServerRequest *request) {
  request->send(request->beginResponse(200, "text/html; charset=utf-8", INDEX_HTML));
}

}  // namespace catled_web
}  // namespace esphome
