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

bool steer = false;
double angularPos = 0;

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


void onDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  if (len >= 1) {
    uint8_t cmd = incomingData[0];
    if (cmd == 1) {          // server tells us to reset
      angularPos = 0;
    }
  }
}


void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(2, OUTPUT);

  for (int i = 0; i < 10; i++) {
    digitalWrite(2, HIGH);
    delay(200);
    digitalWrite(2, LOW);
    delay(200);
  }

  // ESP-NOW init
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    // return;
  } else {
    Serial.println("ESP-NOW succeeded");
  }

  for (int i = 0; i < 20; i++) {
    digitalWrite(2, HIGH);
    delay(100);
    digitalWrite(2, LOW);
    delay(100);
  }

  esp_now_register_send_cb((esp_now_send_cb_t) onSent);
  esp_now_register_recv_cb((esp_now_recv_cb_t) onDataRecv); // NEW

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
  double w = mpu6050.getGyroZ();
  angularPos += w;

  int n = analogRead(33);
  // Serial.print(n);
  // Serial.print("\t");

  String s = String(angularPos);
  // Serial.println(s);
  Payload data;

  // before sending:
  data.angularPos = angularPos;
  data.bend = n;

  if (n <= 600) angularPos = 0;

  esp_err_t result = esp_now_send(serverMAC, (uint8_t*) &data, sizeof(data));
  if (result != ESP_OK) {
    Serial.println("ESP-NOW send error → restarting");
    delay(100);
    esp_restart();
  }

  delay(50);
}
