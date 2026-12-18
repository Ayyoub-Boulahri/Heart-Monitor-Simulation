// Heart monitor data server for the ESP32.
// Sends the same packets as data_server/server.py: one second of waveforms
// plus the vitals, once per second, on ws://<ESP32 address>:8765
//
// Arduino IDE: Tools > Partition Scheme > Huge APP (3MB No OTA)
// Library:     WebSockets by Markus Sattler

#include <WiFi.h>
#include <WebSocketsServer.h>
#include "secrets.h"      // Wi-Fi name and password, copy it from secrets.example.h
#include "stream_data.h"  // patient data, made by make_esp32_data.py

const int SAMPLES = 125;                     // samples per second
const int VITALS = 7;                        // hr, spo2, sys, dia, mean, rr, temp
const int BLOCK_SIZE = VITALS + SAMPLES * 5; // values stored for each second

// "ws" must match the protocol name that Unreal asks for
WebSocketsServer server(8765, "", "ws");

String packet;
int currentSecond = 0;
unsigned long lastSend = 0;

void addWave(const char* name, const int16_t* samples, float scale) {
  char text[16];
  packet += ",\"";
  packet += name;
  packet += "\":[";
  for (int i = 0; i < SAMPLES; i++) {
    snprintf(text, sizeof(text), i ? ",%.3f" : "%.3f", samples[i] / scale);
    packet += text;
  }
  packet += "]";
}

void sendSecond() {
  const int16_t* vitals = PATIENT_DATA + (size_t)currentSecond * BLOCK_SIZE;
  const int16_t* waves = vitals + VITALS;

  packet = "{\"type\":\"waveforms\",\"fs\":125";
  addWave("ecg", waves, 1000);
  addWave("ppg", waves + SAMPLES, 1000);
  addWave("abp", waves + SAMPLES * 2, 100);
  addWave("resp", waves + SAMPLES * 3, 1000);
  addWave("etco2", waves + SAMPLES * 4, 100);

  char text[200];
  snprintf(text, sizeof(text),
           ",\"vitals\":{\"t\":%d,\"hr\":%d,\"spo2\":%d,\"bp_sys\":%d,\"bp_dia\":%d,"
           "\"bp_mean\":%d,\"rr\":%d,\"temp\":%.1f}}",
           currentSecond, vitals[0], vitals[1], vitals[2], vitals[3], vitals[4], vitals[5],
           vitals[6] / 10.0);
  packet += text;

  server.broadcastTXT(packet);
  currentSecond = (currentSecond + 1) % PATIENT_SECONDS;
}

void onClient(uint8_t client, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_CONNECTED) Serial.printf("Client %u connected\n", client);
  if (type == WStype_DISCONNECTED) Serial.printf("Client %u disconnected\n", client);
}

void setup() {
  Serial.begin(115200);
  packet.reserve(8000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  WiFi.setSleep(false);  // steadier timing
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  server.begin();
  server.onEvent(onClient);
  Serial.print("\nServer running on ws://");
  Serial.print(WiFi.localIP());
  Serial.println(":8765");
  lastSend = millis();
}

void loop() {
  server.loop();
  if (millis() - lastSend >= 1000) {
    lastSend += 1000;
    if (server.connectedClients() > 0) sendSecond();
  }
}
