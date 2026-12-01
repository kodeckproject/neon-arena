#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <random>
#include <map>
#include <string>
#include <thread>
using std::abs;
using std::round;
#define PI 3.14159265358979323846
#define constrain(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
constexpr uint16_t WHITE = 65535, BLACK = 0, GREY = 0x8410, CYAN = 0x5E5D, PINK = 0xFB56, ORANGE = 0xFB82,
                   GREEN = 0x07E0;
enum KodeckButton { BUTTON_A, BUTTON_B, BUTTON_START, BUTTON_SELECT, BUTTON_L, BUTTON_R };
struct LGFX_Sprite {
  LGFX_Sprite(void* = nullptr){};
  template <class... T>
  void pushImage(T... t) {};
  template <class... T>
  void pushSprite(T... t) {};
  template <class... T>
  void fillCircle(T... t) {};
  template <class... T>
  void drawCircle(T... t) {};
  template <class... T>
  void fillRect(T... t) {};
  template <class... T>
  void fillRoundRect(T... t) {};
  template <class... T>
  void drawRoundRect(T... t) {};
  template <class... T>
  void drawPixel(T... t) {};
  template <class... T>
  void drawLine(T... t) {};
  template <class... T>
  void setTextSize(T... t) {};
  template <class... T>
  void setTextColor(T... t) {};
  template <class... T>
  void setCursor(T... t) {};
  template <class... T>
  void print(T... t) {};
  void setColorDepth(int) {};
  void setSwapBytes(bool) {};
  void setPsram(bool) {};
  void* createSprite(int, int) { return this; }
};
struct Kodeck {
  int lcd;
  LGFX_Sprite screen;
  struct {
    int x, y;
  } stick;
  struct {
    void beep(float, int, float) {};
    void noise(int, float) {};
    void slide(float, float, int, float) {};
  } sound;
  struct {
    bool begin(const char*) { return true; }
    uint32_t id() { return 1; }
    template <class T>
    bool send(const T&) {
      return true;
    }
    template <class T>
    bool receive(T&, uint32_t*) {
      return false;
    }
  } radio;
  uint8_t heldMask = 0, pressedMask = 0;
  std::map<std::string, int32_t> storage;
  bool held(KodeckButton b) { return heldMask & (1 << b); }
  bool pressed(KodeckButton b) { return pressedMask & (1 << b); }
  void save(const char* k, int32_t v) { storage[k] = v; }
  int32_t load(const char* k, int32_t f) {
    auto i = storage.find(k);
    return i == storage.end() ? f : i->second;
  }
  void begin() {};
  void setFps(int) {};
  uint32_t frame() { return 1; }
  void show() {};
} kodeck;
struct {
  void begin(int) {}
} Serial;
inline uint32_t millis() {
  using namespace std::chrono;
  static auto start = steady_clock::now();
  return (uint32_t)duration_cast<milliseconds>(steady_clock::now() - start).count();
}
inline long random(long a, long b) {
  return a + std::rand() % (b - a);
}
inline long random(long a) {
  return random(0, a);
}
#define PROGMEM

inline void delay(unsigned ms) {
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}
