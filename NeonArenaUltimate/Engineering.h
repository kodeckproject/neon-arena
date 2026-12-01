#pragma once
// Local-only diagnostics. Does not change the NEON09 wire protocol.
// Hardware labels are aliases of SDK 0.1.0 names; swap if PCB labels differ.
#ifndef NEON_BUTTON_X
#define NEON_BUTTON_X BUTTON_SELECT
#endif
#ifndef NEON_BUTTON_Y
#define NEON_BUTTON_Y BUTTON_START
#endif
struct FrameMeter {
  uint32_t since = 0, frames = 0;
  float fps = 0, ms = 0;
  bool primed = false;
  void tick(uint32_t now) {
    if (!primed) {
      since = now;
      primed = true;
      return;
    }
    ++frames;
    uint32_t dt = now - since;
    if (dt >= 500) {
      fps = frames * 1000.f / dt;
      ms = dt / (float)frames;
      since = now;
      frames = 0;
    }
  }
};
FrameMeter frameMeter;
bool showFps = false, engineeringOpen = false;
uint8_t engineeringPage = 0, testPattern = 0;
uint32_t diagnosticTx = 0, diagnosticTxFail = 0, diagnosticRx = 0;
struct HoldTimer {
  uint32_t since = 0;
  bool down = false, fired = false;
  bool tick(bool held, uint32_t now, uint32_t duration) {
    if (!held) {
      down = fired = false;
      return false;
    }
    if (!down) {
      down = true;
      since = now;
    }
    if (!fired && now - since >= duration) {
      fired = true;
      return true;
    }
    return false;
  }
};
HoldTimer engineeringChord, engineeringExit, engineeringNext;
bool engineeringArmed = false;
void setFpsOverlay(bool on) {
  if (showFps != on) {
    showFps = on;
    kodeck.save("showfps", on ? 1 : 0);
  }
}
void loadEngineering() {
  showFps = kodeck.load("showfps", 0) != 0;
}
template <class T>
bool trackedSend(const T& p) {
  bool ok = transport.send(p);
  ++diagnosticTx;
  if (!ok) ++diagnosticTxFail;
  return ok;
}
template <class T>
bool trackedReceive(T& p, uint32_t* from) {
  bool ok = transport.receive(p, from);
  if (ok) ++diagnosticRx;
  return ok;
}
void debugLabel(int x, int y, const char* s, uint16_t c = WHITE, int z = 1) {
  auto& d = kodeck.screen;
  d.setTextSize(z);
  d.setTextColor(c);
  d.setCursor(x, y);
  d.print(s);
}
void drawFpsOverlay() {
  if (!showFps) return;
  char s[24];
  snprintf(s, sizeof s, "FPS %4.1f", frameMeter.fps);
  kodeck.screen.fillRect(252, 218, 68, 22, BLACK);
  debugLabel(258, 225, s, GREEN);
}
void drawEngineering() {
  auto& d = kodeck.screen;
  char b[80];
  d.fillRect(0, 0, 320, 240, 0x0863);
  d.fillRect(0, 0, 320, 28, 0x18C5);
  debugLabel(8, 7, "ENGINEERING", CYAN, 2);
  snprintf(b, sizeof b, "%u/5", engineeringPage + 1);
  debugLabel(278, 10, b, GREY);
  if (engineeringPage == 0) {
    debugLabel(12, 39, "PERFORMANCE / SETTINGS", CYAN);
    d.drawRoundRect(12, 59, 296, 29, 4, 0x37FF);
    d.drawRoundRect(20, 66, 14, 14, 2, GREEN);
    if (showFps) {
      d.drawLine(23, 73, 27, 77, GREEN);
      d.drawLine(27, 77, 32, 68, GREEN);
    }
    debugLabel(43, 69, "Show FPS in game", WHITE);
    debugLabel(260, 69, "A", CYAN);
    snprintf(b, sizeof b, "FPS      %.2f", frameMeter.fps);
    debugLabel(12, 103, b, GREEN, 2);
    snprintf(b, sizeof b, "FRAME    %.2f ms", frameMeter.ms);
    debugLabel(12, 130, b, GREEN);
    snprintf(b, sizeof b, "UPTIME   %lu s", (unsigned long)(millis() / 1000));
    debugLabel(12, 147, b, GREY);
    debugLabel(12, 175, "A: toggle / saved automatically", GREY);
    debugLabel(12, 192, "FPS measured after completed frames", GREY);
  } else if (engineeringPage == 1) {
    debugLabel(12, 39, "INPUT / STICK / TOUCH", CYAN);
    const KodeckButton keys[] = {BUTTON_A, BUTTON_B, NEON_BUTTON_X, NEON_BUTTON_Y, BUTTON_L, BUTTON_R};
    const char* names[] = {"A", "B", "X", "Y", "L", "R"};
    for (int i = 0; i < 6; i++) {
      int x = 12 + i * 50;
      bool down = kodeck.held(keys[i]);
      d.fillRoundRect(x, 57, 43, 24, 4, down ? 0x1465 : 0x18C5);
      d.drawRoundRect(x, 57, 43, 24, 4, down ? GREEN : GREY);
      debugLabel(x + 18, 65, names[i], down ? GREEN : WHITE);
    }
    d.drawCircle(76, 143, 45, GREY);
    d.drawLine(31, 143, 121, 143, 0x39E7);
    d.drawLine(76, 98, 76, 188, 0x39E7);
    d.fillCircle(76 + constrain(kodeck.stick.x, -100, 100) * 42 / 100,
                 143 + constrain(kodeck.stick.y, -100, 100) * 42 / 100, 4, GREEN);
    snprintf(b, sizeof b, "X %+d  Y %+d", kodeck.stick.x, kodeck.stick.y);
    debugLabel(140, 106, b, WHITE);
    debugLabel(140, 125, "L/R optional on prototype", GREY);
#ifdef ARDUINO
    snprintf(b, sizeof b, "TOUCH %s  N=%d", kodeck.touch.ok() ? "OK" : "N/A", kodeck.touch.count);
    debugLabel(140, 145, b, CYAN);
    if (kodeck.touch.count) {
      snprintf(b, sizeof b, "X %d Y %d", kodeck.touch.x, kodeck.touch.y);
      debugLabel(140, 161, b, GREEN);
      d.drawCircle(kodeck.touch.x, kodeck.touch.y, 6, ORANGE);
      d.drawLine(kodeck.touch.x - 8, kodeck.touch.y, kodeck.touch.x + 8, kodeck.touch.y, ORANGE);
      d.drawLine(kodeck.touch.x, kodeck.touch.y - 8, kodeck.touch.x, kodeck.touch.y + 8, ORANGE);
    }
#else
    debugLabel(140, 145, "TOUCH N/A (native)", GREY);
#endif
    debugLabel(12, 198, "Short presses test all buttons", GREY);
  } else if (engineeringPage == 2) {
    debugLabel(12, 39, "DISPLAY / COLOR TEST", CYAN);
    const uint16_t colors[] = {0xF800, 0x07E0, 0x001F, 0xFFFF, 0x0000, 0x8410};
    if (testPattern == 0) {
      for (int i = 0; i < 6; i++) d.fillRect(12 + i * 49, 65, 49, 100, colors[i]);
      for (int i = 0; i < 16; i++) {
        uint16_t v = (i * 31 / 15) << 11 | (i * 63 / 15) << 5 | (i * 31 / 15);
        d.fillRect(12 + i * 18, 171, 18, 19, v);
      }
    } else if (testPattern <= 6)
      d.fillRect(12, 58, 296, 135, colors[testPattern - 1]);
    else {
      d.fillRect(12, 58, 296, 135, BLACK);
      for (int y = 59; y < 192; y += 2)
        for (int x = 13; x < 307; x += 2) d.drawPixel(x, y, WHITE);
    }
    snprintf(b, sizeof b, "A: pattern %u/8", testPattern + 1);
    debugLabel(12, 198, b, GREY);
  } else if (engineeringPage == 3) {
    debugLabel(12, 39, "SYSTEM / BATTERY / AUDIO", CYAN);
#ifdef ARDUINO
    snprintf(b, sizeof b, "HEAP FREE    %lu KiB", (unsigned long)(ESP.getFreeHeap() / 1024));
    debugLabel(12, 62, b, WHITE);
    snprintf(b, sizeof b, "HEAP MIN     %lu KiB", (unsigned long)(ESP.getMinFreeHeap() / 1024));
    debugLabel(12, 80, b, WHITE);
    snprintf(b, sizeof b, "PSRAM FREE   %lu / %lu KiB", (unsigned long)(ESP.getFreePsram() / 1024),
             (unsigned long)(ESP.getPsramSize() / 1024));
    debugLabel(12, 98, b, WHITE);
    snprintf(b, sizeof b, "FLASH        %lu MiB", (unsigned long)(ESP.getFlashChipSize() / 1048576));
    debugLabel(12, 116, b, WHITE);
    snprintf(b, sizeof b, "BATTERY      %.2f V / %d%%", kodeck.battery.volts(), kodeck.battery.percent());
    debugLabel(12, 134, b, GREEN);
    snprintf(b, sizeof b, "USB POWER    %s", kodeck.battery.usb() ? "YES" : "NO");
    debugLabel(12, 152, b, WHITE);
    debugLabel(12, 170, kodeck.sound.ok() ? "AUDIO OK" : "AUDIO N/A", CYAN);
#else
    debugLabel(12, 62, "Hardware metrics N/A (native)", GREY);
#endif
    debugLabel(12, 194, "A: tone   B: sweep", GREY);
  } else {
    debugLabel(12, 39, "RADIO / TRANSPORT", CYAN);
#if defined(NEON_NATIVE) || NEON_USE_UDP
    debugLabel(12, 60, "TRANSPORT UDP", WHITE);
#else
    debugLabel(12, 60, "TRANSPORT ESP-NOW", WHITE);
#endif
    snprintf(b, sizeof b, "LINK INIT   %s", radioOK ? "OK" : "FAILED");
    debugLabel(12, 77, b, radioOK ? GREEN : ORANGE);
    snprintf(b, sizeof b, "LOCAL ID    %08lX", (unsigned long)transport.id());
    debugLabel(12, 94, b, WHITE);
    snprintf(b, sizeof b, "TX %lu   API FAIL %lu", (unsigned long)diagnosticTx,
             (unsigned long)diagnosticTxFail);
    debugLabel(12, 111, b, WHITE);
    snprintf(b, sizeof b, "RX %lu   PACKET %u B", (unsigned long)diagnosticRx, (unsigned)sizeof(Packet));
    debugLabel(12, 128, b, WHITE);
#if defined(ARDUINO) && !NEON_USE_UDP
    snprintf(b, sizeof b, "PEERS %d   QUEUE DROPS %lu", kodeck.radio.players(),
             (unsigned long)kodeck.radio.lost());
    debugLabel(12, 145, b, WHITE);
#else
    debugLabel(12, 145, "Radio peer/drop count N/A", GREY);
#endif
    debugLabel(12, 166, "TX success is not delivery ACK", GREY);
    debugLabel(12, 183, "A: reset local counters", GREY);
    debugLabel(12, 198, "RTT / RF packet loss: not measured", GREY);
  }
  d.fillRect(0, 218, 320, 22, 0x18C5);
  debugLabel(8, 225, "HOLD Y: NEXT PAGE   HOLD X: EXIT", CYAN);
}
// Returns true when diagnostic mode owns the frame; no game actions are processed.
bool engineeringTick(uint32_t now) {
  bool x = kodeck.held(NEON_BUTTON_X), y = kodeck.held(NEON_BUTTON_Y);
  if (!engineeringOpen) {
    if (mode != MENU) {
      engineeringChord.tick(false, now, 1200);
      return false;
    }
    if (engineeringChord.tick(x && y, now, 1200)) {
      engineeringOpen = true;
      engineeringArmed = false;
      engineeringPage = 0;
      testPattern = 0;
    } else
      return x && y;
  }
  if (!engineeringArmed) {
    if (!x && !y) {
      engineeringArmed = true;
      engineeringExit.tick(false, now, 900);
      engineeringNext.tick(false, now, 900);
    }
    drawEngineering();
    return true;
  }
  if (engineeringExit.tick(x && !y, now, 900)) {
    engineeringOpen = false;
    engineeringArmed = false;
    return true;
  }
  if (engineeringNext.tick(y && !x, now, 900)) engineeringPage = (engineeringPage + 1) % 5;
  if (kodeck.pressed(BUTTON_A)) {
    if (engineeringPage == 0)
      setFpsOverlay(!showFps);
    else if (engineeringPage == 2)
      testPattern = (testPattern + 1) % 8;
    else if (engineeringPage == 3)
      kodeck.sound.beep(880, 180, .35f);
    else if (engineeringPage == 4)
      diagnosticTx = diagnosticTxFail = diagnosticRx = 0;
  }
  if (engineeringPage == 3 && kodeck.pressed(BUTTON_B)) kodeck.sound.slide(400, 1600, 250, .35f);
  drawEngineering();
  return true;
}
