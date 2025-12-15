#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <MPU6050_tockn.h>
#include "esp_system.h"

struct Payload {
  double angularPos;   // or int32_t if needed
  uint16_t bend;           // 0–4095 fits in 12 bits (uint16_t is fine)
};

MPU6050 mpu6050(Wire);

uint8_t serverMAC[6] = {0xE4, 0x65, 0xB8, 0xDA, 0x10, 0xA4};

void onSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  if (status == ESP_NOW_SEND_SUCCESS) {
    // Serial.println("Delivery OK");
    digitalWrite(2, HIGH);
  } else {
    Serial.println("Delivery FAILED → Restarting...");
    delay(100);
    esp_restart();
  }
  delay(20);
  digitalWrite(2, LOW);
}


void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(2, OUTPUT);

  for (int i = 0; i < 5; i++) {
    digitalWrite(2, HIGH);
    delay(100);
    digitalWrite(2, LOW);
    delay(100);
  }

  // ESP-NOW init
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    // return;
  } else {
    Serial.println("ESP-NOW succeeded");
  }

  esp_now_register_send_cb((esp_now_send_cb_t) onSent);

  // Add peer (server)
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, serverMAC, 6);
  peerInfo.channel = 0;   // same WiFi channel automatically
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);

  // IMU setup
  mpu6050.begin();
  mpu6050.calcGyroOffsets(true);
}

void loop() {
  mpu6050.update();
  double x = mpu6050.getAccX();
  double y = mpu6050.getAccY();
  double z = mpu6050.getAccZ();
  double m = sqrt(x * x + y * y + z * z);
  Serial.println(m);

  esp_err_t result = esp_now_send(serverMAC, (uint8_t*) &m, sizeof(double));
  if (result != ESP_OK) {
    Serial.println("ESP-NOW send error → restarting");
    delay(100);
    esp_restart();
  }

  delay(50);
}