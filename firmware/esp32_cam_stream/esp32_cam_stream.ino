#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ==========================================
// WI-FI CREDENTIALS (MATCHES MAIN ESP32 AP)
// ==========================================
const char* STA_SSID = "RC_FPV_CAR";
const char* STA_PASS = "rcfpv2026";

IPAddress localIP(192, 168, 4, 2);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

// AI-Thinker ESP32-CAM Pinout
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define FLASH_LED_PIN      4

#define PART_BOUNDARY "123456789000000000000987654321"
static const char* STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* STREAM_BOUNDARY     = "\r\n--" PART_BOUNDARY "\r\n";
static const char* STREAM_PART         = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

httpd_handle_t stream_httpd = NULL;
httpd_handle_t cmd_httpd    = NULL;

static void blinkErrorAndRestart() {
  for (int i = 0; i < 2; i++) {
    digitalWrite(FLASH_LED_PIN, HIGH);
    delay(35);
    digitalWrite(FLASH_LED_PIN, LOW);
    delay(150);
  }
  delay(1200);
  ESP.restart();
}

static esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;
  size_t jpg_buf_len = 0;
  uint8_t *jpg_buf = NULL;
  char part_buf[64];
  int nullFrames = 0;

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  res = httpd_resp_set_type(req, STREAM_CONTENT_TYPE);
  if (res != ESP_OK) return res;

  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) {
      if (++nullFrames > 50) {
        res = ESP_FAIL;
        break;
      }
      delay(10);
      continue;
    }
    nullFrames = 0;

    if (fb->format != PIXFORMAT_JPEG) {
      bool ok = frame2jpg(fb, 80, &jpg_buf, &jpg_buf_len);
      esp_camera_fb_return(fb);
      fb = NULL;
      if (!ok) {
        res = ESP_FAIL;
        break;
      }
    } else {
      jpg_buf_len = fb->len;
      jpg_buf = fb->buf;
    }

    size_t hlen = snprintf(part_buf, sizeof(part_buf), STREAM_PART, (unsigned int)jpg_buf_len);
    res = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, part_buf, hlen);
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, (const char *)jpg_buf, jpg_buf_len);

    if (fb) {
      esp_camera_fb_return(fb);
      fb = NULL;
      jpg_buf = NULL;
    } else if (jpg_buf) {
      free(jpg_buf);
      jpg_buf = NULL;
    }

    if (res != ESP_OK) break;
  }
  return res;
}

static esp_err_t cmd_handler(httpd_req_t *req) {
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  char query[96];
  char varName[24];
  char valStr[16];

  if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK &&
      httpd_query_key_value(query, "var", varName, sizeof(varName)) == ESP_OK &&
      httpd_query_key_value(query, "val", valStr, sizeof(valStr)) == ESP_OK) {

    int val = atoi(valStr);
    sensor_t *s = esp_camera_sensor_get();

    if (strcmp(varName, "framesize") == 0 && s) {
      s->set_framesize(s, (framesize_t)val); // 5=QVGA, 8=VGA, 9=SVGA
    } else if (strcmp(varName, "quality") == 0 && s) {
      s->set_quality(s, constrain(val, 10, 40));
    } else if (strcmp(varName, "hmirror") == 0 && s) {
      s->set_hmirror(s, val ? 1 : 0);
    } else if (strcmp(varName, "vflip") == 0 && s) {
      s->set_vflip(s, val ? 1 : 0);
    } else if (strcmp(varName, "flash") == 0) {
      digitalWrite(FLASH_LED_PIN, val ? HIGH : LOW);
    }

    httpd_resp_sendstr(req, "OK");
    return ESP_OK;
  }

  httpd_resp_send_404(req);
  return ESP_FAIL;
}

void startCameraServers() {
  if (cmd_httpd == NULL) {
    httpd_config_t cmd_cfg = HTTPD_DEFAULT_CONFIG();
    cmd_cfg.server_port       = 80;
    cmd_cfg.ctrl_port         = 32768;
    cmd_cfg.lru_purge_enable  = true;
    cmd_cfg.send_wait_timeout = 5;
    cmd_cfg.recv_wait_timeout = 5;

    httpd_uri_t cmd_uri = {
      .uri       = "/cmd",
      .method    = HTTP_GET,
      .handler   = cmd_handler,
      .user_ctx  = NULL
    };
    if (httpd_start(&cmd_httpd, &cmd_cfg) == ESP_OK) {
      httpd_register_uri_handler(cmd_httpd, &cmd_uri);
    }
  }

  if (stream_httpd == NULL) {
    httpd_config_t stream_cfg = HTTPD_DEFAULT_CONFIG();
    stream_cfg.server_port       = 81;
    stream_cfg.ctrl_port         = 32769;
    stream_cfg.lru_purge_enable  = true;
    stream_cfg.send_wait_timeout = 5;
    stream_cfg.recv_wait_timeout = 5;

    httpd_uri_t stream_uri = {
      .uri       = "/stream",
      .method    = HTTP_GET,
      .handler   = stream_handler,
      .user_ctx  = NULL
    };
    if (httpd_start(&stream_httpd, &stream_cfg) == ESP_OK) {
      httpd_register_uri_handler(stream_httpd, &stream_uri);
    }
  }
}

void connectToRoverAP() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.config(localIP, gateway, subnet);
  WiFi.begin(STA_SSID, STA_PASS);

  Serial.print("Connecting to RC_FPV_CAR");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  // Let the 5V buck rail settle and let the main ESP32 finish steering
  // calibration + start the RC_FPV_CAR SoftAP before initializing OV2640
  delay(1800);

  camera_config_t config = {}; // Zero-init all fields (prevents random init failures)
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode    = CAMERA_GRAB_LATEST;

  if (psramFound()) {
    config.frame_size   = FRAMESIZE_SVGA; // Pre-allocates PSRAM headroom up to SVGA
    config.jpeg_quality = 14;
    config.fb_count     = 2;
    config.fb_location  = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size   = FRAMESIZE_QVGA;
    config.jpeg_quality = 16;
    config.fb_count     = 1;
    config.fb_location  = CAMERA_FB_IN_DRAM;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed (0x%x) — restarting...\n", err);
    blinkErrorAndRestart();
  }

  // Start at QVGA (320x240) for low-latency FPV; HUD lets you switch up to SVGA live
  sensor_t *s = esp_camera_sensor_get();
  if (s) s->set_framesize(s, FRAMESIZE_QVGA);

  connectToRoverAP();
  startCameraServers();

  if (cmd_httpd == NULL || stream_httpd == NULL) {
    Serial.println("HTTP server start failed — restarting...");
    blinkErrorAndRestart();
  }

  Serial.printf("ESP32-CAM ready at http://%s:81/stream\n", WiFi.localIP().toString().c_str());
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    delay(200);
    connectToRoverAP();
  }
  if (cmd_httpd == NULL || stream_httpd == NULL) {
    startCameraServers();
  }
  delay(500);
}