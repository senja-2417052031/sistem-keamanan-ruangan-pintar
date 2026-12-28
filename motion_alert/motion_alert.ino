#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "esp_camera.h"

const char* SSID = "NAMA_WIFI";
const char* PASS = "PASSWORD_WIFI";
const String TOKEN = "TOKEN_BOT";
const String CHAT_ID = "CHAT_ID_KAMU";

#define PIR_PIN 13
#define RX_UNO 14
bool terkunci = true;          // tetap true kalau Uno belum disambung
unsigned long terakhir = 0;

void setupKamera() {           // pin untuk board AI-Thinker
  camera_config_t c = {};
  c.pin_pwdn = 32;  c.pin_reset = -1; c.pin_xclk = 0;
  c.pin_sccb_sda = 26; c.pin_sccb_scl = 27;
  c.pin_d7 = 35; c.pin_d6 = 34; c.pin_d5 = 39; c.pin_d4 = 36;
  c.pin_d3 = 21; c.pin_d2 = 19; c.pin_d1 = 18; c.pin_d0 = 5;
  c.pin_vsync = 25; c.pin_href = 23; c.pin_pclk = 22;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0; c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_VGA;
  c.jpeg_quality = 12; c.fb_count = 1;
  if (esp_camera_init(&c) != ESP_OK) Serial.println("Kamera gagal");
}

void kirimFoto() {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return;
  WiFiClientSecure client;
  client.setInsecure();        // cukup untuk purwarupa
  if (client.connect("api.telegram.org", 443)) {
    String head = "--batas\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + CHAT_ID +
      "\r\n--batas\r\nContent-Disposition: form-data; name=\"caption\"\r\n\r\nGerakan terdeteksi!" +
      "\r\n--batas\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"foto.jpg\"\r\n" +
      "Content-Type: image/jpeg\r\n\r\n";
    String tail = "\r\n--batas--\r\n";
    client.println("POST /bot" + TOKEN + "/sendPhoto HTTP/1.1");
    client.println("Host: api.telegram.org");
    client.println("Content-Type: multipart/form-data; boundary=batas");
    client.println("Content-Length: " + String(head.length() + fb->len + tail.length()));
    client.println("Connection: close");
    client.println();
    client.print(head);
    for (size_t i = 0; i < fb->len; i += 1024)
      client.write(fb->buf + i, min((size_t)1024, fb->len - i));
    client.print(tail);
    Serial.println(client.readStringUntil('\n'));
    client.stop();
  }
  esp_camera_fb_return(fb);
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, RX_UNO, -1);
  pinMode(PIR_PIN, INPUT_PULLDOWN);
  setupKamera();
  WiFi.begin(SSID, PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("WiFi terhubung");
  delay(30000);                // pemanasan sensor PIR
}

void loop() {
  if (Serial2.available()) {
    String s = Serial2.readStringUntil('\n');
    s.trim();
    if (s == "LOCKED") terkunci = true;
    if (s == "UNLOCKED") terkunci = false;
  }
  if (terkunci && digitalRead(PIR_PIN) == HIGH && millis() - terakhir > 15000) {
    terakhir = millis();
    kirimFoto();
  }
}
