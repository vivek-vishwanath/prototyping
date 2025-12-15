#include <WiFi.h>
#include <esp_now.h>

struct Payload {
  double angularPos;
  uint16_t bend;
};

int threshold = 1500;

uint8_t client1MAC[6] = {0xA0, 0xB7, 0x65, 0x47, 0x02, 0x08};
uint8_t client2MAC[6] = {0xE4, 0x65, 0xB8, 0xDA, 0x35, 0x68};

void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (info->src_addr[0] == client1MAC[0]) {
    Payload received;
    memcpy(&received, data, sizeof(received));
    bool grip = received.bend > threshold;
    if (grip)
      Serial.println(received.angularPos);
    uint8_t resetCommand = !grip;
    esp_now_send(client1MAC, &resetCommand, 1);
    digitalWrite(2, LOW);
    delay(15);
    digitalWrite(2, HIGH);
  } else {
    double acceleration;
    memcpy(&acceleration, data, sizeof(double));
    if (acceleration > 2.5) {
      Serial.println("THROW");
    }
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  // Must add the client as a peer so server can send back!
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, client1MAC, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add client as peer");
  }

  digitalWrite(2, HIGH);
  Serial.println("ESP-NOW server ready.");
}


void loop() {
  delay(50);
}
