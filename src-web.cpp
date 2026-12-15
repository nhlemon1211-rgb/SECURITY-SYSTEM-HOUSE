// HTTP :80 (/, /capture, /log, /photo) + :81 (/stream MJPEG) — hai server riêng để stream không chặn request khác
// (mẫu CameraWebServer của Espressif).
#include <esp_camera.h>
#include <esp_http_server.h>

#include "app.h"
#include "config.h"

static const char INDEX_HTML[] = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>ESP32 Security Cam</title>
<style>body{font-family:sans-serif;margin:16px;background:#111;color:#eee}img{width:100%;max-width:800px}
a{color:#6cf}</style></head><body><h2>ESP32 Security Cam</h2>
<img id="v"><p><a href="/capture">📷 Chụp ảnh</a> · <a href="/log">📜 Lịch sử ra/vào</a></p>
<script>// Qua Cloudflare Tunnel (https) /stream được route sang :81; trong LAN gọi thẳng :81
document.getElementById('v').src = location.protocol==='https:' ? '/stream' : 'http://'+location.hostname+':81/stream';
</script></body></html>)HTML";

static String htmlEscape(const std::string& s) {
  String o;
  for (char c : s) {
    if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '&') o += "&amp;";
    else o += c;
  }
  return o;
}

static esp_err_t indexHandler(httpd_req_t* req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, INDEX_HTML, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t captureHandler(httpd_req_t* req) {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return httpd_resp_send_500(req);
  httpd_resp_set_type(req, "image/jpeg");
  esp_err_t r = httpd_resp_send(req, (const char*)fb->buf, fb->len);
  esp_camera_fb_return(fb);
  return r;
}

static esp_err_t logHandler(httpd_req_t* req) {
  String h = "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'>"
             "<style>body{font-family:monospace;background:#111;color:#eee}a{color:#6cf}</style>"
             "<h3>Lịch sử (mới nhất ở cuối)</h3><pre>time | event | mode | photo\n";
  for (auto& l : storageHistory(HISTORY_WEB_LINES)) {
    String line = htmlEscape(l);
    int p = line.indexOf("/img/");
    if (p > 0) line = line.substring(0, p) + "<a href='/photo?f=" + line.substring(p) + "'>ảnh</a>";
    h += line + "\n";
  }
  h += "</pre><a href='/'>← live</a>";
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, h.c_str(), h.length());
}

static esp_err_t photoHandler(httpd_req_t* req) {
  char q[128], f[96];
  if (httpd_req_get_url_query_str(req, q, sizeof q) != ESP_OK || httpd_query_key_value(q, "f", f, sizeof f) != ESP_OK)
    return httpd_resp_send_404(req);
  String path(f);
  if (!path.startsWith("/img/") || path.indexOf("..") >= 0) return httpd_resp_send_404(req);
  std::vector<uint8_t> data;
  if (!storageRead(path, data)) return httpd_resp_send_404(req);
  httpd_resp_set_type(req, "image/jpeg");
  return httpd_resp_send(req, (const char*)data.data(), data.size());
}

static esp_err_t streamHandler(httpd_req_t* req) {
  httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=frame");
  char part[96];
  for (;;) {
    if (g_streamPaused) {  // đang quay clip → nhường camera
      delay(100);
      continue;
    }
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) return ESP_FAIL;
    int n = snprintf(part, sizeof part, "\r\n--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
                     (unsigned)fb->len);
    esp_err_t r = httpd_resp_send_chunk(req, part, n);
    if (r == ESP_OK) r = httpd_resp_send_chunk(req, (const char*)fb->buf, fb->len);
    esp_camera_fb_return(fb);
    if (r != ESP_OK) return r;  // client đóng
  }
}

void webStart() {
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  httpd_handle_t main = nullptr, stream = nullptr;
  httpd_uri_t uris[] = {
      {"/", HTTP_GET, indexHandler, nullptr},
      {"/capture", HTTP_GET, captureHandler, nullptr},
      {"/log", HTTP_GET, logHandler, nullptr},
      {"/photo", HTTP_GET, photoHandler, nullptr},
  };
  if (httpd_start(&main, &cfg) == ESP_OK)
    for (auto& u : uris) httpd_register_uri_handler(main, &u);

  cfg.server_port = 81;
  cfg.ctrl_port += 1;
  httpd_uri_t s = {"/stream", HTTP_GET, streamHandler, nullptr};
  if (httpd_start(&stream, &cfg) == ESP_OK) httpd_register_uri_handler(stream, &s);
  Serial.println("[web] :80 / /capture /log  ·  :81 /stream");
}
