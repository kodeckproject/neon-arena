#pragma once
#ifdef NEON_NATIVE
#include "desktop/native/NativeTransport.h"
#else
// Transport boundary: game packets do not depend on ESP-NOW directly.
// Define NEON_USE_UDP=1 and set credentials to use a shared Wi-Fi LAN.
#ifndef NEON_USE_UDP
#define NEON_USE_UDP 0
#endif
#if NEON_USE_UDP
#include <WiFi.h>
#include <WiFiUdp.h>
#ifndef NEON_WIFI_SSID
#define NEON_WIFI_SSID "YOUR_SSID"
#define NEON_WIFI_PASSWORD "YOUR_PASSWORD"
#endif
#endif
class ArenaTransport {
#if NEON_USE_UDP
  WiFiUDP udp;
  uint32_t identity = 0;
  static constexpr uint16_t port = 42725;
#endif
 public:
  bool begin() {
#if NEON_USE_UDP
    WiFi.mode(WIFI_STA);
    WiFi.begin(NEON_WIFI_SSID, NEON_WIFI_PASSWORD);
    uint32_t t = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t < 8000) delay(50);
    identity = esp_random() | 1;
    return WiFi.status() == WL_CONNECTED && udp.begin(port);
#else
    return kodeck.radio.begin("NEON09");
#endif
  }
  uint32_t id() {
#if NEON_USE_UDP
    return identity;
#else
    return kodeck.radio.id();
#endif
  }
  template <class T>
  bool send(const T& p) {
#if NEON_USE_UDP
    IPAddress ip = WiFi.localIP(), mask = WiFi.subnetMask(), broadcast;
    for (int i = 0; i < 4; i++) broadcast[i] = ip[i] | (~mask[i]);
    if (!udp.beginPacket(broadcast, port)) return false;
    udp.write((uint8_t*)&identity, 4);
    udp.write((const uint8_t*)&p, sizeof p);
    return udp.endPacket() == 1;
#else
    return kodeck.radio.send(p);
#endif
  }
  template <class T>
  bool receive(T& p, uint32_t* from) {
#if NEON_USE_UDP
    int n;
    while ((n = udp.parsePacket()) > 0) {
      if (n == sizeof(T) + 4 && udp.read((uint8_t*)from, 4) == 4 &&
          udp.read((uint8_t*)&p, sizeof p) == sizeof p)
        return true;
      while (udp.available()) udp.read();
    }
    return false;
#else
    return kodeck.radio.receive(p, from);
#endif
  }
};
ArenaTransport transport;

#endif  // NEON_NATIVE
