#pragma once
#include "Assets.h"
#include "HullAssets.h"
LGFX_Sprite arena(&kodeck.lcd);
bool arenaReady = false;
int cachedMap = -1, cachedDestroyed = -1;
uint32_t cachedRevision = 0;
uint16_t shade(uint16_t c, int k) {
  return (((((c >> 11) & 31) * k / 256) & 31) << 11) | (((((c >> 5) & 63) * k / 256) & 63) << 5) |
         ((c & 31) * k / 256);
}
void initGraphics() {
  arena.setColorDepth(16);
  arena.setPsram(true);
  // The map and wall art in Assets.h is plain RGB565. Without this LovyanGFX reads
  // 16-bit image data as byte-swapped, and the floor turns into orange noise.
  arena.setSwapBytes(true);
  kodeck.screen.setSwapBytes(true);
  arenaReady = arena.createSprite(320, 240) != nullptr;
}
void floorArt(LGFX_Sprite& d) {
  if (mapId == 4) {
    d.fillRect(0, 0, 320, 240, 0x10A5);
    for (int y = 34; y < 218; y += 16)
      for (int x = 0; x < 320; x += 16) {
        d.fillRect(x + 1, y + 1, 15, 15, ((x + y) / 16 % 2) ? 0x18E7 : 0x18C6);
        d.drawPixel(x + 3, y + 3, 0x39CB);
      }
    return;
  }
  for (int y = 0; y < 240; y++) d.pushImage(0, y, 320, 1, arenaPixels[mapId] + y * 320);
}
void wallArt(LGFX_Sprite& d, bool destroyed) {
  for (int i = 0; i < 6; i++) {
    auto w = maps[mapId][i];
    if ((mapId != 4 && wallHP[i] == WALL_MAX) || (destroyed != (wallHP[i] == 0))) continue;
    if (mapId == 4) {
      if (!wallHP[i]) {
        for (int j = 0; j < 10; j++)
          d.fillRect(w.x + 2 + j * 13 % (w.w - 3), w.y + 2 + j * 11 % (w.h - 3), 3, 2, 0x526B);
      } else {
        d.fillRect(w.x + 3, w.y + 4, w.w, w.h, BLACK);
        d.fillRect(w.x, w.y, w.w, w.h, 0x3A6B);
        d.drawLine(w.x, w.y, w.x + w.w - 1, w.y, 0x9D34);
        d.drawLine(w.x + 2, w.y + 2, w.x + 2, w.y + w.h - 3, CYAN);
        d.drawLine(w.x + 4, w.y + 4, w.x + w.w - 4, w.y + w.h - 4, 0x6370);
        d.fillRect(w.x + 2, w.y + w.h - 4, (w.w - 4) * wallHP[i] / WALL_MAX, 2, ORANGE);
      }
      continue;
    }
    if (!wallHP[i]) {
      uint16_t row[80];
      int width = w.w + 5;
      for (int y = 0; y < w.h + 5; y++) {
        for (int x = 0; x < width; x++) row[x] = arenaPixels[mapId][(120 + y % 16) * 320 + 96 + x % 16];
        d.pushImage(w.x, w.y + y, width, 1, row);
      }
      for (int k = 0; k < 12; k++) {
        int x = w.x + 2 + (k * 17 + i * 7) % (w.w - 3), y = w.y + 2 + (k * 13 + i * 3) % (w.h - 3);
        d.fillRect(x, y, 2 + k % 3, 2, 0x4209);
        d.drawPixel(x, y, 0x7BCF);
      }
    } else {
      d.fillRect(w.x + 2, w.y + w.h - 4, w.w - 4, 2, 0x2948);
      d.fillRect(w.x + 2, w.y + w.h - 4, (w.w - 4) * wallHP[i] / WALL_MAX, 2, ORANGE);
      d.drawLine(w.x + w.w / 2, w.y + 2, w.x + w.w / 2 - 4, w.y + w.h / 2, BLACK);
      if (wallHP[i] < 60) d.drawLine(w.x + w.w / 2 - 4, w.y + w.h / 2, w.x + w.w - 3, w.y + w.h - 4, BLACK);
    }
  }
}
void center(int y, const char* s, uint16_t c = WHITE, int z = 1) {
  label((320 - (int)strlen(s) * 6 * z) / 2, y, s, c, z);
}
void panel() {
  auto& d = kodeck.screen;
  d.fillRoundRect(12, 10, 296, 220, 8, 0x0863);
  d.drawRoundRect(12, 10, 296, 220, 8, 0x37FF);
}
void tankArt(const Tank& t, int x, int y, bool hud = false, int maximum = 0) {
  auto& d = kodeck.screen;
  uint16_t c = palette[t.l.color];
  int angle = (((int)lroundf((hud ? t.a : t.body) * 16 / (2 * PI)) % 16) + 16) % 16;
  int spriteClass = maximum == 250 ? 6 : t.l.cls;
  int size = (maximum == 250 ? 18 : classes[t.l.cls].radius) * 2 + 14;
  const uint16_t* sprite = hullPixels[spriteClass][angle];
  d.fillCircle(x + 2, y + 3, size / 3, BLACK);
  for (int sy = 0; sy < size; sy++)
    for (int sx = 0; sx < size; sx++) {
      uint16_t px = sprite[(sy * 48 / size) * 48 + sx * 48 / size];
      if (px == 0xF81F) continue;
      int r = (px >> 11) & 31, g = (px >> 5) & 63, b = px & 31;
      if (b > r + 4 && g > r * 2 + 6) {
        int k = constrain((g + b * 2) * 2, 45, 255);
        px = shade(c, k);
      }
      d.drawPixel(x + sx - size / 2, y + sy - size / 2, px);
    }
  float co = cosf(t.a), si = sinf(t.a);
  int len = classes[t.l.cls].radius + 5 + (t.l.gun == 3 ? 6 : 0);
  d.fillCircle(x, y, 5, shade(c, 130));
  d.drawCircle(x, y, 5, c);
  for (int k = -(t.l.gun == 4 ? 2 : 1); k <= (t.l.gun == 4 ? 2 : 1); k++)
    d.drawLine(x - si * k, y + co * k, x + co * len - si * k, y + si * len + co * k,
               k ? shade(c, 130) : WHITE);
  if (t.shield && !hud) d.drawCircle(x, y, classes[t.l.cls].radius + 3, shade(c, 160));
  if (!hud) {
    d.fillRect(x - 10, y + size / 2, 20, 2, 0x2948);
    d.fillRect(x - 10, y + size / 2,
               20 * std::min((int)t.hp, maximum ? maximum : (int)classes[t.l.cls].hp) /
                   (maximum ? maximum : classes[t.l.cls].hp),
               2, c);
  }
}
struct Particle {
  float x, y, vx, vy;
  uint8_t life;
  uint16_t c;
};
Particle fx[72]{};
int fxNext = 0;
uint8_t prevHP[P]{}, prevLife[N]{};
float bx[N]{}, by[N]{};
bool fxReady = false;
uint8_t prevWall[6]{};
void burst(float x, float y, uint16_t c, int n) {
  for (int i = 0; i < n; i++) {
    float a = random(628) * .01f, v = random(10, 45) * .1f;
    fx[fxNext++ % 72] = {x, y, cosf(a) * v, sinf(a) * v, (uint8_t)random(8, 20), c};
  }
}
void effects() {
  auto& d = kodeck.screen;
  if (!fxReady) {
    for (auto& p : fx) p.life = 0;
    for (int i = 0; i < P; i++) prevHP[i] = tanks[i].hp;
    for (int i = 0; i < N; i++) prevLife[i] = 0;
    for (int i = 0; i < 6; i++) prevWall[i] = wallHP[i];
    fxReady = true;
  }
  for (int i = 0; i < 6; i++) {
    if (prevWall[i] && !wallHP[i]) {
      auto w = maps[mapId][i];
      burst(w.x + w.w / 2, w.y + w.h / 2, ORANGE, 30);
    }
    prevWall[i] = wallHP[i];
  }
  for (int i = 0; i < P; i++)
    if (on(i)) {
      auto& t = tanks[i];
      if (t.hp < prevHP[i] || t.hp > prevHP[i] + 20) burst(t.x, t.y, ORANGE, 18);
      prevHP[i] = t.hp;
    }
  for (int i = 0; i < N; i++) {
    auto& b = shots[i];
    if (prevLife[i] && !b.life) burst(bx[i], by[i], ORANGE, 7);
    if (b.life) {
      bx[i] = b.x;
      by[i] = b.y;
    }
    prevLife[i] = b.life;
  }
  for (auto& p : fx)
    if (p.life) {
      p.x += p.vx;
      p.y += p.vy;
      p.vx *= .91f;
      p.vy *= .91f;
      p.life--;
      if (p.x > 2 && p.x < 318 && p.y > 33 && p.y < 217)
        d.fillCircle(p.x, p.y, p.life > 10 ? 2 : 1, shade(p.c, 50 + p.life * 10));
    }
}
void draw() {
  auto& d = kodeck.screen;
  int destroyed = 0;
  if (started)
    for (int i = 0; i < 6; i++)
      if (!wallHP[i]) destroyed |= 1 << i;
  if (cachedMap != mapId || cachedDestroyed != destroyed || cachedRevision != mapRevision) {
    cachedRevision = mapRevision;
    if (cachedMap != mapId) fxReady = false;
    cachedMap = mapId;
    cachedDestroyed = destroyed;
    if (arenaReady) {
      floorArt(arena);
      if (started) wallArt(arena, true);
    }
  }
  if (arenaReady)
    arena.pushSprite(&d, 0, 0);
  else {
    floorArt(d);
    if (started) wallArt(d, true);
  }
  char buf[64];
  if (started) wallArt(d, false);
  if (mode == EDITOR) {
    for (int i = 0; i < 6; i++) wallHP[i] = WALL_MAX;
    floorArt(d);
    wallArt(d, false);
    auto w = maps[4][editWall];
    d.drawRoundRect(w.x - 2, w.y - 2, w.w + 4, w.h + 4, 2, 0xFFE0);
    d.fillRect(0, 0, 320, 32, BLACK);
    snprintf(buf, sizeof buf, "WALL %d  %s  %d %d %d %d", editWall + 1,
             editField == 0   ? "X"
             : editField == 1 ? "Y"
             : editField == 2 ? "W"
                              : "H",
             w.x, w.y, w.w, w.h);
    label(4, 4, buf, CYAN);
    label(4, 19, "A WALL  STICK Y FIELD X EDIT", WHITE);
    d.fillRect(0, 218, 320, 22, BLACK);
    label(4, 225, "Y SAVE / X EXIT", WHITE);
    return;
  }
  if (!started || mode == MENU || mode == CONFIG || mode == PROFILE || mode == BROWSE || mode == SHOP) {
    fxReady = false;
    panel();
    center(19, "NEON ARENA / ULTIMATE", 0x37FF, 2);
    if (mode == MENU) {
      const char* opts[] = {"CREATE PARTY", "FIND PARTY", "SOLO vs BOTS", "CUSTOMIZE",
                            "PROFILE",      "SHOP",       "MAP EDITOR",   "PARTY PIN"};
      for (int i = 0; i < 8; i++) {
        int y = 43 + i * 17;
        d.fillRoundRect(40, y, 240, 15, 4, i == menu ? 0x2250 : 0x18C5);
        center(y + 3, opts[i], i == menu ? WHITE : GREY);
      }
      center(185, mapNames[mapId], CYAN);
      center(196, gameNames[gameType], ORANGE);
      center(208, "L/R or STICK X: MAP / B MODE", GREY);
      if (!radioOK) center(216, "RADIO OFF - SOLO ONLY", ORANGE);
    } else if (mode == PINMENU) {
      center(58, "PRIVATE PARTY PIN (0000 = OPEN)", WHITE);
      snprintf(buf, sizeof buf, "%04u", partyPin);
      center(100, buf, CYAN, 3);
      snprintf(buf, sizeof buf, "DIGIT %d", 4 - pinDigit);
      center(138, buf, ORANGE);
      center(180, "A DIGIT  L/R or STICK X  Y SAVE", GREY);
      center(207, "USE SAME PIN ON JOINING CONSOLES", GREY);
    } else if (mode == CONFIG) {
      const char* names[] = {"TANK", "WEAPON", "COLOR", "TEAM", "ABILITY", "ARMOR", "ENGINE"};
      const char* values[] = {classes[build.cls].name,  weapons[build.gun].name,
                              colorNames[build.color],  build.team ? "MAGENTA" : "CYAN",
                              abilities[build.ability], armorNames[build.armor],
                              engines[build.engine]};
      for (int i = 0; i < 7; i++) {
        int y = 43 + i * 18;
        d.fillRoundRect(23, y, 188, 17, 3, i == field ? 0x2250 : 0x18C5);
        label(29, y + 4, names[i], GREY);
        label(84, y + 4, values[i], i == field ? WHITE : CYAN);
      }
      Tank t{};
      t.l = build;
      t.hp = classes[build.cls].hp;
      t.a = kodeck.frame() * .035f;
      tankArt(t, 255, 100, true);
      snprintf(buf, sizeof(buf), "HP %d  SPD %.1f  ARM %d%%", classes[build.cls].hp,
               classes[build.cls].speed * speedFactor(build),
               (int)lroundf((1 - classes[build.cls].armor * armorFactor(build)) * 100));
      label(25, 165, buf, CYAN);
      snprintf(buf, sizeof(buf), "DMG %d x%d  RATE %.1f/s", weapons[build.gun].damage,
               weapons[build.gun].pellets, 30.f / weapons[build.gun].cooldown);
      label(25, 181, buf, ORANGE);
      center(207, "L/R or STICK X   Y SAVE", GREY);
    } else if (mode == PROFILE) {
      snprintf(buf, sizeof(buf), "LEVEL %lu  XP %lu", (unsigned long)(1 + xp / 500), (unsigned long)xp);
      center(65, buf, CYAN, 2);
      snprintf(buf, sizeof(buf), "MATCHES %lu  WINS %lu", (unsigned long)matches, (unsigned long)wins);
      center(105, buf);
      snprintf(buf, sizeof(buf), "KILLS %lu  CREDITS %lu", (unsigned long)kills, (unsigned long)credits);
      center(130, buf, ORANGE);
      snprintf(buf, sizeof(buf), "BADGES %d / 8", __builtin_popcount(owned));
      center(155, buf, CYAN);
      center(207, "X BACK", GREY);
    } else if (mode == SHOP) {
      snprintf(buf, sizeof(buf), "COLLECTOR BADGES / %lu CR", (unsigned long)credits);
      center(43, buf, ORANGE);
      const char* names[] = {"BRONZE", "SILVER", "GOLD", "PLATINUM", "NEON", "PHANTOM", "TITAN", "LEGEND"};
      for (int i = 0; i < 8; i++) {
        int y = 62 + i * 17;
        if (i == shopChoice) d.fillRect(22, y - 2, 276, 15, 0x2250);
        d.fillCircle(30, y + 4, 4, palette[i]);
        snprintf(buf, sizeof(buf), "%s  %s", names[i], (owned & (1u << i)) ? "OWNED" : "");
        label(42, y, buf, CYAN);
        if (!(owned & (1u << i))) {
          snprintf(buf, sizeof(buf), "%u CR", shopPrices[i]);
          label(235, y, buf, ORANGE);
        }
      }
      center(207, "A BUY   X BACK", GREY);
    } else if (mode == BROWSE) {
      center(43, "NEARBY PARTIES", WHITE);
      for (int i = 0; i < 8; i++) {
        int y = 62 + i * 17;
        if (i == choice) d.fillRect(22, y - 2, 276, 15, 0x2250);
        auto& p = parties[i];
        if (p.id && millis() - p.seen < 2500) {
          snprintf(buf, sizeof(buf), "%04lX  %d/%d %s %s", (unsigned long)(p.id & 0xffff),
                   countPlayers(p.mask), p.game >= 4 ? 4 : 8, gameNames[p.game], mapNames[p.map]);
          label(25, y, buf, (p.flags & 4) ? ORANGE : CYAN);
        } else
          label(25, y, "---", GREY);
      }
      center(207, "A JOIN   X BACK", GREY);
    } else {
      snprintf(buf, sizeof(buf), "PARTY %04lX   %d/%d  %s",
               (unsigned long)((mode == HOST ? transport.id() : hostId) & 0xffff), countPlayers(active),
               lobbyLimit(), gameNames[gameType]);
      center(45, buf, CYAN);
      for (int i = 0; i < P; i++) {
        int y = 62 + i * 15;
        d.fillRoundRect(25, y, 270, 14, 3, 0x18C5);
        if (on(i)) {
          auto& t = tanks[i];
          d.fillCircle(39, y + 7, 4, palette[t.l.color]);
          snprintf(buf, sizeof(buf), "P%d %s / %s / T%d%s", i + 1, classes[t.l.cls].name,
                   weapons[t.l.gun].name, t.l.team + 1,
                   i == 0                   ? " HOST"
                   : (readyMask & (1 << i)) ? " OK"
                                            : " ...");
          label(51, y + 3, buf, WHITE);
        } else
          label(51, y + 3, pve() && i >= 4 ? "AI RESERVED" : "OPEN SLOT", GREY);
      }
      center(185, mapNames[mapId], CYAN);
      center(200, mode == HOST ? "B MODE  L/R MAP  Y PLAY" : "Y READY / UNREADY", GREY);
      center(215, "X BACK", GREY);
    }
    return;
  }
  if (gameType == 3) {
    for (int k = 0; k < 2; k++) {
      int x = flagX[k], y = flagY;
      if (carrier[k] < P && on(carrier[k])) {
        x = tanks[carrier[k]].x;
        y = tanks[carrier[k]].y - 12;
      }
      uint16_t c = k ? PINK : CYAN;
      d.drawCircle(flagX[k], flagY, 12, c);
      d.drawLine(x, y - 8, x, y + 5, WHITE);
      d.fillRect(x + 1, y - 8, 8, 6, c);
    }
  }
  if (gameType == 2) {
    uint16_t c = zoneOwner ? (zoneOwner == 1 ? CYAN : PINK) : GREY;
    d.drawCircle(zoneX[mapId], zoneY[mapId], 25, c);
    d.drawCircle(zoneX[mapId], zoneY[mapId], 24, c);
    d.fillRect(zoneX[mapId] - 15, zoneY[mapId] + 26, 30, 3, 0x2948);
    d.fillRect(zoneX[mapId] - 15, zoneY[mapId] + 26, zoneTicks / 2, 3, c);
  }
  for (int k = 0; k < 3; k++)
    if (pickupMask & (1 << k)) {
      int x = pickupX[k], y = pickupY[k];
      d.fillRoundRect(x - 6, y - 6, 13, 13, 2, 0x1465);
      d.drawRoundRect(x - 6, y - 6, 13, 13, 2, GREEN);
      d.fillRect(x - 1, y - 4, 3, 9, WHITE);
      d.fillRect(x - 4, y - 1, 9, 3, WHITE);
    }
  effects();
  for (int i = 0; i < N; i++) {
    auto& b = shots[i];
    if (!b.life) continue;
    uint16_t c = palette[tanks[b.owner].l.color];
    int r = tanks[b.owner].l.gun == 3 ? 4 : 3;
    d.fillCircle(b.x, b.y, r + 2, shade(c, 80));
    d.fillCircle(b.x, b.y, r, c);
    d.drawPixel(b.x, b.y, WHITE);
  }
  for (int i = 0; i < P; i++)
    if (alive(i)) {
      auto& t = tanks[i];
      if (t.cloak && i != mySlot && (!teams || t.l.team != tanks[mySlot].l.team)) continue;
      tankArt(t, t.x, t.y, false, maxHP(i));
      if (boss(i)) {
        d.drawCircle(t.x, t.y, 22, ORANGE);
        d.drawCircle(t.x, t.y, 23, t.hp < 125 ? ORANGE : palette[4]);
      }
      snprintf(buf, sizeof(buf), boss(i) ? "BOSS" : "%d%s", i + 1, i == mySlot ? "*" : "");
      label(t.x - 5, t.y - classes[t.l.cls].radius - 14, buf,
            teams ? (t.l.team ? PINK : CYAN) : palette[t.l.color]);
    }
  d.fillRect(0, 0, 320, 32, 0x0863);
  d.fillRect(0, 218, 320, 22, 0x0863);
  for (int i = 0; i < P; i++)
    if (on(i)) {
      auto& t = tanks[i];
      int x = (i % 4) * 80, y = (i / 4) * 16;
      snprintf(buf, sizeof(buf), "P%d %dK", i + 1, t.score);
      label(x + 5, y + 1, buf, palette[t.l.color]);
      d.fillRect(x + 5, y + 10, 68, 4, 0x2948);
      d.fillRect(x + 5, y + 10, 68 * t.hp / maxHP(i), 4, palette[t.l.color]);
    }
  if (pve())
    snprintf(buf, sizeof(buf), "%s W%d/%d", gameNames[gameType], wave, waveLimit());
  else
    snprintf(buf, sizeof(buf), "%s  %s  %d/%d", gameNames[gameType], weapons[tanks[mySlot].l.gun].name,
             teamScore[0], teamScore[1]);
  label(5, 225, buf, CYAN);
  if (showFps) {
    label(204, 219, "A FIRE", GREY);
    label(204, 230, "B SKILL", GREY);
  } else
    label(204, 225, "A FIRE B SKILL", GREY);
  if (pve() && !winner) {
    if (intermission) {
      d.fillRoundRect(65, 91, 190, 43, 5, 0x0863);
      center(98, "WAVE CLEARED", GREEN, 2);
      snprintf(buf, sizeof(buf), "NEXT IN %d", (intermission + 29) / 30);
      center(120, buf, WHITE);
    } else if (!alive(mySlot))
      center(38, "DOWN - WAIT FOR WAVE", ORANGE);
    else if (boss(7) && alive(7)) {
      d.fillRect(90, 36, 140, 5, 0x2948);
      d.fillRect(90, 36, 140 * tanks[7].hp / 250, 5, ORANGE);
    }
  }
  if (winner) {
    panel();
    bool win = teams ? winner == tanks[mySlot].l.team + 1 : winner == mySlot + 1;
    center(85, win ? "VICTORY" : "DEFEAT", win ? GREEN : ORANGE, 3);
    center(135, mode == JOIN ? "WAIT FOR HOST" : "Y: NEXT MATCH", WHITE);
  }
}
