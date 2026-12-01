#pragma once
#include <Kodeck.h>
#include <math.h>
#include <algorithm>
#include <esp_system.h>
#include "Transport.h"
constexpr int P = 8, N = 48, MAP_COUNT = 5, TARGET = 10;
struct Rect {
  int x, y, w, h;
};
Rect maps[5][6] = {{{65, 48, 18, 55},
                    {237, 147, 18, 55},
                    {125, 91, 70, 20},
                    {145, 160, 30, 30},
                    {237, 48, 40, 18},
                    {42, 174, 40, 18}},
                   {{85, 45, 24, 55},
                    {211, 150, 24, 55},
                    {142, 75, 36, 36},
                    {142, 139, 36, 36},
                    {50, 145, 45, 22},
                    {225, 70, 45, 22}},
                   {{75, 75, 44, 22},
                    {201, 153, 44, 22},
                    {145, 45, 30, 47},
                    {145, 158, 30, 47},
                    {55, 142, 24, 35},
                    {241, 73, 24, 35}},
                   {{80, 45, 36, 36},
                    {204, 169, 36, 36},
                    {80, 169, 36, 36},
                    {204, 45, 36, 36},
                    {143, 107, 34, 36},
                    {247, 108, 28, 30}},
                   {{72, 46, 24, 36},
                    {228, 166, 24, 36},
                    {112, 76, 36, 16},
                    {172, 158, 36, 16},
                    {218, 56, 24, 20},
                    {78, 166, 24, 20}}};
const char* mapNames[] = {"NEON FOUNDRY", "REACTOR CORE", "FROZEN DEPOT", "CRIMSON VAULT", "CUSTOM ARENA"};
struct Class {
  const char* name;
  uint8_t hp, radius;
  float speed, armor;
};
const Class classes[] = {{"SCOUT", 75, 9, 3.0f, 1.0f},  {"ASSAULT", 110, 11, 2.2f, 1.0f},
                         {"HEAVY", 170, 13, 1.5f, .8f}, {"HUNTER", 90, 10, 2.5f, 1.0f},
                         {"MEDIC", 120, 11, 2.0f, .9f}, {"TITAN", 200, 14, 1.3f, .72f}};
struct Weapon {
  const char* name;
  uint8_t damage, cooldown, pellets;
  float speed, spread;
};
const Weapon weapons[] = {{"CANNON", 32, 15, 1, 6.0f, 0},     {"AUTOCANNON", 12, 5, 1, 7.0f, 0},
                          {"SHOTGUN", 14, 22, 3, 5.5f, .23f}, {"RAILGUN", 65, 33, 1, 12.0f, 0},
                          {"ROCKET", 48, 30, 1, 4.0f, 0},     {"TESLA", 18, 9, 1, 9.0f, 0},
                          {"FLAME", 8, 3, 3, 3.8f, .3f},      {"LASER", 9, 3, 1, 15.0f, 0},
                          {"MINE", 75, 50, 1, 0, 0},          {"PLASMA", 45, 24, 1, 4.5f, 0}};
const uint16_t palette[] = {0x37FF, 0xF9B0, 0x07E0, 0xFD20, 0xA81F, 0xFFE0, 0xFFFF, 0x041F};
const char* colorNames[] = {"CYAN", "PINK", "GREEN", "ORANGE", "VIOLET", "YELLOW", "WHITE", "BLUE"};
const char* abilities[] = {"TURBO", "SHIELD", "REPAIR", "EMP", "CLOAK", "OVERDRIVE"};
const char* armorNames[] = {"STANDARD", "LIGHT", "REINFORCED", "COMPOSITE"};
const char* engines[] = {"BALANCED", "SPORT", "ECO"};
struct Loadout {
  uint8_t cls, gun, color, team, ability, armor, engine;
};
Loadout build{1, 0, 0, 0, 0, 0, 0};
uint32_t xp = 0, matches = 0, wins = 0, kills = 0, credits = 0;
bool rewarded = false;
float speedFactor(const Loadout& l) {
  const float a[] = {1, 1.15f, .82f, .92f}, e[] = {1, 1.18f, .9f};
  return a[l.armor] * e[l.engine];
}
float armorFactor(const Loadout& l) {
  const float a[] = {1, 1.12f, .8f, .88f};
  return a[l.armor];
}
struct __attribute__((packed)) Input {
  int8_t x, y;
  uint8_t buttons, aim = 0;
};
struct Tank {
  float x, y, a;
  uint8_t hp, score, fire, dash, shield, emp, cloak, overdrive;
  uint16_t abilityCD;
  Loadout l;
  float body = 0;
};
struct Shot {
  float x, y, vx, vy;
  uint8_t owner, life, damage, gun;
};
Tank tanks[P]{};
Shot shots[N]{};
uint32_t ids[P]{}, seen[P]{}, lastSeq[P]{};
Input inputs[P]{};
uint8_t mapId = 0, active = 0, winner = 0, teamScore[2]{}, mySlot = 0;
uint8_t readyMask = 0, gameType = 0, zoneOwner = 0, zoneTicks = 0, pickupMask = 7;
bool localReady = false;
uint16_t roundId = 0, rewardRound = 0;
uint16_t pickupTimer[3]{};
uint8_t carrier[2] = {255, 255};
const int flagX[2] = {28, 292};
constexpr int flagY = 125;
uint32_t owned = 0;
int shopChoice = 0;
const uint16_t shopPrices[] = {100, 160, 240, 350, 500, 700, 850, 1000};
constexpr uint8_t GAME_COUNT = 6, WALL_MAX = 120;
uint8_t wallHP[6] = {120, 120, 120, 120, 120, 120}, wave = 0, intermission = 0;
uint16_t bossClock = 0;
const char* gameNames[] = {"FFA", "TEAM", "DOMINATION", "CTF", "SURVIVAL", "BOSS RUSH"};
bool pve() {
  return gameType >= 4;
}
int waveLimit() {
  return gameType == 5 ? 3 : 5;
}
bool boss(int i) {
  return pve() && i == 7 && wave && (gameType == 5 || wave == 3 || wave == 5);
}
int maxHP(int i) {
  return boss(i) ? 250 : classes[tanks[i].l.cls].hp;
}
int lobbyLimit() {
  return pve() ? 4 : P;
}
bool alive(int i) {
  return (active & (1 << i)) && tanks[i].hp;
}
int humans() {
  int n = 0;
  for (int i = 0; i < 4; i++)
    if (active & (1 << i)) n++;
  return n;
}
const int pickupX[3] = {25, 295, 130}, pickupY[3] = {125, 125, 198};
const int zoneX[5] = {160, 160, 160, 160, 160}, zoneY[5] = {135, 125, 125, 65, 125};
bool teams = false, started = false, radioOK = false;
enum Mode { MENU, CONFIG, PROFILE, BROWSE, HOST, JOIN, SOLO, SHOP, EDITOR, PINMENU };
Mode mode = MENU;
enum Kind { AD = 1, HELLO, ASSIGN, CONTROL, STATE, LEAVE, HANDOFF };
constexpr uint32_t MAGIC = 0x4E413039;
// Two pages per snapshot, same sequence; publish only when both arrive.
struct __attribute__((packed)) WireTank {
  uint16_t x;
  uint8_t y, a, hp, score, cls, gun, color, team, ability, armor, engine, status;
};
struct __attribute__((packed)) WireShot {
  uint8_t x, y, flags;
};
struct __attribute__((packed)) Packet {
  uint32_t magic, session, target, seq;
  uint8_t kind, map, mask, flags, winner, slot, s0, s1;
  Loadout load;
  Input in;
  WireTank t[P / 2];
  WireShot b[N / 2];
  uint16_t round;
  uint8_t ready, game, zone, progress, pickups, carrier[2], wall[6], wave, intermission;
  uint8_t body[4], geom[12];
  uint16_t pin;
};
static_assert(sizeof(Packet) <= 200, "packet too big");
Packet pending[2]{};
uint8_t pendingMask = 0;
uint32_t pendingSeq = 0;
uint8_t hostCapable = 0;
uint16_t partyPin = 0, joinPin = 0;
int editWall = 0, editField = 0, pinDigit = 0;
uint32_t mapRevision = 0;
uint32_t session = 0, hostId = 0, seq = 0, lastRx = 0, lastTx = 0, lastAd = 0, lastStep = 0, clientSeq = 0;
struct Party {
  uint32_t id, session, seen;
  uint8_t mask, map, flags, game;
};
Party parties[8]{};
int menu = 0, field = 0, choice = 0, latch = 0, horizontalLatch = 0;
uint8_t oldHP = 0, oldScore = 0;
#include "Engineering.h"
int countPlayers(uint8_t mask) {
  int n = 0;
  for (int i = 0; i < P; i++) n += (mask >> i) & 1;
  return n;
}
bool on(int i) {
  return active & (1 << i);
}
float clampf(float v, float a, float b) {
  return fmaxf(a, fminf(b, v));
}
int hitWall(float x, float y, float r) {
  for (int i = 0; i < 6; i++) {
    if (!wallHP[i]) continue;
    auto& w = maps[mapId][i];
    float dx = x - clampf(x, w.x, w.x + w.w), dy = y - clampf(y, w.y, w.y + w.h);
    if (dx * dx + dy * dy < r * r) return i;
  }
  return -1;
}
bool blocked(float x, float y, float r) {
  return x - r < 3 || x + r > 317 || y - r < 33 || y + r > 217 || hitWall(x, y, r) >= 0;
}
// Custom rectangles are even pixels, bounded, and keep spawn/objective corridors clear.
bool validMap(const Rect* rs) {
  for (int i = 0; i < 6; i++) {
    auto w = rs[i];
    if (w.x < 48 || w.y < 36 || w.w < 8 || w.h < 8 || w.w > 60 || w.h > 60 || w.x + w.w > 272 ||
        w.y + w.h > 214 || ((w.x | w.y | w.w | w.h) & 1))
      return false;
    for (int j = 0; j < i; j++) {
      auto z = rs[j];
      if (w.x < z.x + z.w + 4 && w.x + w.w + 4 > z.x && w.y < z.y + z.h + 4 && w.y + w.h + 4 > z.y)
        return false;
    }
    const int cx[] = {160, 130}, cy[] = {125, 198};
    for (int k = 0; k < 2; k++) {
      float dx = cx[k] - clampf(cx[k], w.x, w.x + w.w), dy = cy[k] - clampf(cy[k], w.y, w.y + w.h);
      if (dx * dx + dy * dy < 30 * 30) return false;
    }
  }
  return true;
}
void encodeMap(uint8_t* out, int page) {
  for (int j = 0; j < 3; j++) {
    auto w = maps[4][page * 3 + j];
    out[j * 4] = w.x / 2;
    out[j * 4 + 1] = w.y / 2;
    out[j * 4 + 2] = w.w / 2;
    out[j * 4 + 3] = w.h / 2;
  }
}
bool installMap(const uint8_t* a, const uint8_t* b) {
  Rect rs[6];
  for (int i = 0; i < 6; i++) {
    auto v = (i < 3 ? a : b) + (i % 3) * 4;
    rs[i] = {v[0] * 2, v[1] * 2, v[2] * 2, v[3] * 2};
  }
  if (!validMap(rs)) return false;
  if (memcmp(maps[4], rs, sizeof rs)) {
    memcpy(maps[4], rs, sizeof rs);
    ++mapRevision;
  }
  return true;
}
void saveMap() {
  for (int i = 0; i < 6; i++) {
    char k[12];
    snprintf(k, sizeof k, "map%d", i);
    auto w = maps[4][i];
    kodeck.save(k, (uint32_t)(w.x / 2) | ((uint32_t)(w.y / 2) << 8) | ((uint32_t)(w.w / 2) << 16) |
                       ((uint32_t)(w.h / 2) << 24));
  }
}
void loadMap() {
  uint8_t bytes[24];
  for (int i = 0; i < 6; i++) {
    char k[12];
    snprintf(k, sizeof k, "map%d", i);
    auto w = maps[4][i];
    uint32_t n = kodeck.load(k, (uint32_t)(w.x / 2) | ((uint32_t)(w.y / 2) << 8) |
                                    ((uint32_t)(w.w / 2) << 16) | ((uint32_t)(w.h / 2) << 24));
    for (int j = 0; j < 4; j++) bytes[i * 4 + j] = n >> (8 * j);
  }
  installMap(bytes, bytes + 12);
}
uint8_t wireAngle(float a) {
  return (uint8_t)lroundf((atan2f(sinf(a), cosf(a)) + PI) * 255 / (2 * PI));
}
float readAngle(uint8_t a) {
  return a * (2 * PI / 255) - PI;
}
void sanitize(Loadout& l) {
  l.cls %= 6;
  l.gun %= 10;
  l.color %= 8;
  l.team %= 2;
  l.ability %= 6;
  l.armor %= 4;
  l.engine %= 3;
}
void spawn(int i) {
  auto& t = tanks[i];
  const int sx[] = {28, 292, 28, 292, 28, 292, 28, 292}, sy[] = {55, 195, 195, 55, 100, 150, 150, 100};
  t.x = sx[i];
  t.y = sy[i];
  if (gameType == 3) {
    int x = flagX[t.l.team];
    const int ys[] = {49, 80, 110, 141, 172, 202};
    for (int n = 0; n < 6; n++) {
      int y = ys[(i / 2 + n) % 6];
      bool free = !blocked(x, y, classes[t.l.cls].radius);
      for (int j = 0; j < P; j++)
        if (j != i && on(j) && tanks[j].hp &&
            hypotf(x - tanks[j].x, y - tanks[j].y) < classes[t.l.cls].radius + classes[tanks[j].l.cls].radius)
          free = false;
      if (free) {
        t.x = x;
        t.y = y;
        break;
      }
    }
  }
  if (pve()) {
    const int ys[] = {49, 96, 151, 201};
    t.x = i < 4 ? 28 : 292;
    t.y = ys[i % 4];
  }
  t.a = t.body = t.x > 160 ? PI : 0;
  t.hp = maxHP(i);
  t.fire = 10;
  t.dash = 0;
  t.shield = 45;
  t.emp = t.cloak = t.overdrive = 0;
  t.abilityCD = 0;
}
void startWave() {
  ++wave;
  intermission = 0;
  bossClock = 0;
  active &= 15;
  for (auto& b : shots) b = {};
  int enemies = gameType == 5 ? std::min(4, (int)wave + 1) : std::min(4, 1 + (int)wave);
  for (int i = 4; i < 8; i++) {
    tanks[i] = {};
    if (i < 8 - enemies) continue;
    active |= 1 << i;
    tanks[i].l = {(uint8_t)(boss(i) ? 5 : ((i + wave) % 4)),
                  (uint8_t)(boss(i) ? 9 : (wave + i) % 10),
                  (uint8_t)(boss(i) ? 4 : 1),
                  1,
                  (uint8_t)(boss(i) ? 1 : 0),
                  0,
                  0};
    spawn(i);
    tanks[i].shield = 15;
  }
  for (int i = 0; i < 4; i++)
    if (on(i)) {
      tanks[i].l.team = 0;
      if (!tanks[i].hp)
        spawn(i);
      else
        tanks[i].hp = std::min(maxHP(i), (int)tanks[i].hp + 25);
    }
}
void resetMatch() {
  rewarded = false;
  wave = intermission = 0;
  bossClock = 0;
  for (auto& h : wallHP) h = WALL_MAX;
  if (pve()) active &= 15;
  carrier[0] = carrier[1] = 255;
  zoneOwner = zoneTicks = 0;
  pickupMask = 7;
  for (auto& v : pickupTimer) v = 0;
  winner = 0;
  teamScore[0] = teamScore[1] = 0;
  for (auto& b : shots) b = {};
  for (auto& t : tanks) t.hp = 0;
  for (int i = 0; i < P; i++)
    if (on(i)) {
      tanks[i].score = 0;
      spawn(i);
    }
  if (pve() && started) startWave();
  oldHP = tanks[mySlot].hp;
  oldScore = 0;
}
Input localInput() {
  return {(int8_t)(abs(kodeck.stick.x) > 18 ? constrain(kodeck.stick.x, -100, 100) : 0),
          (int8_t)(abs(kodeck.stick.y) > 18 ? constrain(kodeck.stick.y, -100, 100) : 0),
          (uint8_t)((kodeck.held(BUTTON_A) ? 1 : 0) | (kodeck.held(BUTTON_B) ? 2 : 0) |
                    (started && kodeck.held(BUTTON_L) ? 8 : 0) | (started && kodeck.held(BUTTON_R) ? 16 : 0)),
          0};
}
void sendPacket(Kind kind, uint32_t target = 0, uint8_t slot = 0) {
  if (!radioOK) return;
  Packet p{};
  p.magic = MAGIC;
  p.session = session;
  p.target = target;
  p.seq = ++seq;
  p.kind = kind;
  p.map = mapId;
  p.mask = active;
  p.flags = (teams ? 1 : 0) | (started ? 2 : 0) | ((mode == HOST && partyPin) ? 4 : 0);
  p.pin = (mode == JOIN && kind == HELLO) ? joinPin : 0;
#ifndef NEON_NATIVE
  if (kind == HELLO) p.flags |= 8;
#endif
  p.winner = winner;
  p.slot = slot;
  p.s0 = teamScore[0];
  p.s1 = teamScore[1];
  p.load = build;
  p.in = localInput();
  p.round = roundId;
  p.ready = (mode == JOIN ? localReady : readyMask);
  p.game = gameType;
  p.zone = zoneOwner;
  p.progress = zoneTicks;
  p.pickups = pickupMask;
  p.carrier[0] = carrier[0];
  p.carrier[1] = carrier[1];
  p.wave = wave;
  p.intermission = intermission;
  for (int j = 0; j < 6; j++) p.wall[j] = wallHP[j];
  if (kind == STATE) {
    for (int page = 0; page < 2; page++) {
      p.slot = page;
      encodeMap(p.geom, page);
      for (int i = 0; i < P / 2; i++) {
        auto& t = tanks[page * (P / 2) + i];
        p.body[i] = wireAngle(t.body);
        p.t[i] = {
            (uint16_t)lroundf(t.x),
            (uint8_t)lroundf(t.y),
            wireAngle(t.a),
            t.hp,
            t.score,
            t.l.cls,
            t.l.gun,
            t.l.color,
            t.l.team,
            t.l.ability,
            t.l.armor,
            t.l.engine,
            (uint8_t)((t.shield ? 1 : 0) | (t.cloak ? 2 : 0) | (t.emp ? 4 : 0) | (t.overdrive ? 8 : 0))};
      }
      for (int i = 0; i < N / 2; i++) {
        auto& b = shots[page * (N / 2) + i];
        p.b[i] = {(uint8_t)(clampf(b.x, 0, 319) * .5f), (uint8_t)(clampf(b.y, 0, 239) * .5f),
                  (uint8_t)(b.life ? (1 | (b.owner << 1)) : 0)};
      }
      trackedSend(p);
    }
  } else
    trackedSend(p);
}
void enter(Mode m) {
  if (mode == JOIN && hostId) sendPacket(LEAVE, hostId);
  mode = m;
  hostCapable = 0;
  rewarded = false;
  rewardRound = 0;
  roundId = 0;
  readyMask = 0;
  localReady = false;
  active = 0;
  started = false;
  winner = 0;
  session = 0;
  hostId = 0;
  seq = 0;
  clientSeq = 0;
  pendingMask = 0;
  pendingSeq = 0;
  mySlot = 0;
  lastRx = lastTx = lastAd = 0;
  lastStep = millis();
  for (int i = 0; i < P; i++) {
    ids[i] = seen[i] = lastSeq[i] = 0;
    inputs[i] = {};
    tanks[i] = {};
  }
  for (auto& b : shots) b = {};
  if (m == HOST || m == SOLO) {
    teams = gameType != 0;
    session = esp_random() | 1;
    active = 1;
    ids[0] = transport.id();
    tanks[0].l = build;
    if (m == SOLO) {
      active = pve() ? 1 : 255;
      for (int i = 1; i < P; i++)
        tanks[i].l = {(uint8_t)(i % 6), (uint8_t)i, (uint8_t)i, (uint8_t)(build.team ^ (i % 2))};
      started = true;
      roundId = 1;
      teams = gameType != 0;
    }
    resetMatch();
  }
}
void receiveRadio() {
  if (!radioOK) return;
  Packet p;
  uint32_t from;
  for (int budget = 0; budget < 64 && trackedReceive(p, &from); budget++) {
    uint32_t now = millis();
    if (p.magic != MAGIC || !from || from == transport.id() || (p.target && p.target != transport.id()) ||
        p.map >= MAP_COUNT || p.game >= GAME_COUNT)
      continue;
    if (p.kind == AD && mode == BROWSE) {
      int k = -1;
      for (int i = 0; i < 8; i++)
        if (parties[i].id == from) {
          k = i;
          break;
        }
      if (k < 0)
        for (int i = 0; i < 8; i++)
          if (!parties[i].id || now - parties[i].seen > 2500) {
            k = i;
            break;
          }
      if (k >= 0) parties[k] = {from, p.session, now, p.mask, p.map, p.flags, p.game};
      continue;
    }
    if (p.session != session) continue;
    if (mode == HOST) {
      int k = -1;
      for (int i = 1; i < P; i++)
        if (ids[i] == from) {
          k = i;
          break;
        }
      if (p.kind == HELLO && (!started || k >= 0) && (!partyPin || p.pin == partyPin)) {
        if (started && k >= 0) {
          seen[k] = now;
          sendPacket(ASSIGN, from, k);
          continue;
        }
        if (k < 0)
          for (int i = 1; i < lobbyLimit(); i++)
            if (!on(i)) {
              k = i;
              break;
            }
        if (k >= 0) {
          if (!on(k)) {
            lastSeq[k] = 0;
            inputs[k] = {};
            readyMask &= ~(1 << k);
          }
          ids[k] = from;
          seen[k] = now;
          active |= 1 << k;
          if (p.flags & 8)
            hostCapable |= 1 << k;
          else
            hostCapable &= ~(1 << k);
          sanitize(p.load);
          tanks[k].l = p.load;
          spawn(k);
          sendPacket(ASSIGN, from, k);
        }
      } else if (k >= 0 && p.kind == CONTROL) {
        if (lastSeq[k] && (int32_t)(p.seq - lastSeq[k]) <= 0) continue;
        lastSeq[k] = p.seq;
        seen[k] = now;
        inputs[k] = {(int8_t)constrain(p.in.x, -100, 100), (int8_t)constrain(p.in.y, -100, 100),
                     (uint8_t)(p.in.buttons & 31), p.in.aim};
        if (!started) {
          sanitize(p.load);
          tanks[k].l = p.load;
          if ((p.ready & 1) && p.map == mapId && p.game == gameType)
            readyMask |= 1 << k;
          else
            readyMask &= ~(1 << k);
        }
      } else if (k >= 0 && p.kind == LEAVE) {
        active &= ~(1 << k);
        readyMask &= ~(1 << k);
        ids[k] = 0;
        lastSeq[k] = 0;
      }
    } else if (mode == JOIN && from == hostId) {
      if (p.kind == HANDOFF && p.slot > 0 && p.slot < P) {
        uint32_t replacement, next;
        memcpy(&replacement, p.geom, 4);
        memcpy(&next, p.geom + 4, 4);
        if (!replacement || !next || replacement == hostId) continue;
        uint16_t pin = joinPin;
        bool chosen = replacement == transport.id() && mySlot == p.slot;
        mode = MENU;
        mapId = p.map;
        gameType = p.game;
        if (chosen) {
          partyPin = pin;
          enter(HOST);
          session = next;
        } else {
          enter(JOIN);
          joinPin = pin;
          hostId = replacement;
          session = next;
          lastRx = now;
        }
        continue;
      }
      if (p.kind == ASSIGN && p.slot > 0 && p.slot < P) {
        mySlot = p.slot;
        lastRx = now;
      }
      if (p.kind == STATE && mySlot && p.slot < 2 && (!clientSeq || (int32_t)(p.seq - clientSeq) > 0)) {
        if (!pendingMask || (int32_t)(p.seq - pendingSeq) > 0) {
          pendingSeq = p.seq;
          pendingMask = 0;
        }
        if (p.seq != pendingSeq) continue;
        pending[p.slot] = p;
        pendingMask |= 1 << p.slot;
        if (pendingMask != 3) continue;
        auto& q = pending[0];
        auto& r = pending[1];
        if (q.map != r.map || q.mask != r.mask || q.round != r.round || q.flags != r.flags ||
            q.game != r.game || q.wave != r.wave || q.intermission != r.intermission ||
            memcmp(q.wall, r.wall, 6)) {
          pendingMask = 0;
          continue;
        }
        if (q.map == 4 && !installMap(q.geom, r.geom)) {
          pendingMask = 0;
          continue;
        }
        pendingMask = 0;
        clientSeq = q.seq;
        lastRx = now;
        if (!started && mapId != q.map) localReady = false;
        mapId = q.map;
        active = q.mask;
        if (roundId != q.round) {
          roundId = q.round;
          rewarded = false;
        }
        if (!started && gameType != q.game) localReady = false;
        readyMask = q.ready;
        gameType = q.game;
        wave = q.wave;
        intermission = q.intermission;
        for (int j = 0; j < 6; j++) wallHP[j] = std::min((int)q.wall[j], (int)WALL_MAX);
        zoneOwner = q.zone <= 2 ? q.zone : 0;
        zoneTicks = q.progress;
        pickupMask = q.pickups & 7;
        started = q.flags & 2;
        teams = q.flags & 1;
        winner = q.winner;
        teamScore[0] = q.s0;
        teamScore[1] = q.s1;
        for (int k = 0; k < 2; k++) carrier[k] = q.carrier[k] < P ? q.carrier[k] : 255;
        for (int i = 0; i < P; i++) {
          auto& t = tanks[i];
          auto w = pending[i / (P / 2)].t[i % (P / 2)];
          t.x = w.x;
          t.y = w.y;
          t.a = readAngle(w.a);
          t.body = readAngle(pending[i / (P / 2)].body[i % (P / 2)]);
          t.hp = w.hp;
          t.score = w.score;
          t.l = {w.cls, w.gun, w.color, w.team, w.ability, w.armor, w.engine};
          sanitize(t.l);
          t.shield = w.status & 1;
          t.cloak = w.status & 2;
          t.emp = w.status & 4;
          t.overdrive = w.status & 8;
        }
        for (int i = 0; i < N; i++) {
          auto w = pending[i / (N / 2)].b[i % (N / 2)];
          shots[i].x = w.x * 2;
          shots[i].y = w.y * 2;
          shots[i].life = w.flags & 1;
          shots[i].owner = (w.flags >> 1) & 7;
        }
        if (!on(mySlot)) enter(BROWSE);
      }
    }
  }
}
// Planned host departure: nominate an ESP-capable peer, start a fresh lobby/session.
// This is not checkpoint migration; an unexpected host crash still requires a new party.
bool handoff() {
  if (mode != HOST) return false;
  int k = -1;
  for (int i = 1; i < P; i++)
    if (on(i) && (hostCapable & (1 << i)) && ids[i] && millis() - seen[i] < 1000) {
      k = i;
      break;
    }
  if (k < 0) return false;
  Packet p{};
  p.magic = MAGIC;
  p.session = session;
  p.kind = HANDOFF;
  p.map = mapId;
  p.game = gameType;
  p.slot = k;
  p.seq = ++seq;
  uint32_t next = esp_random() | 1;
  memcpy(p.geom, &ids[k], 4);
  memcpy(p.geom + 4, &next, 4);
  for (int i = 0; i < 3; i++) {
    trackedSend(p);
#ifndef NEON_NATIVE
    delay(12);
#endif
  }
  return true;
}
bool enemy(int i, int j) {
  return i != j && alive(j) && (!teams || tanks[i].l.team != tanks[j].l.team);
}
bool clearTank(int i, float x, float y) {
  int r = classes[tanks[i].l.cls].radius;
  if (blocked(x, y, r)) return false;
  for (int j = 0; j < P; j++)
    if (j != i && alive(j) && hypotf(x - tanks[j].x, y - tanks[j].y) < r + classes[tanks[j].l.cls].radius)
      return false;
  return true;
}
bool enemy(int i, int j);
void moveTank(int i, Input in) {
  auto& t = tanks[i];
  auto c = classes[t.l.cls];
  auto w = weapons[t.l.gun];
  if (t.fire) t.fire--;
  if (t.dash) t.dash--;
  if (t.shield) t.shield--;
  if (t.emp) t.emp--;
  if (t.cloak) t.cloak--;
  if (t.overdrive) t.overdrive--;
  if (t.abilityCD) t.abilityCD--;
  float x = in.x * .01f, y = in.y * .01f, m = hypotf(x, y);
  if (m > .01f) {
    t.body = atan2f(y, x);
    if (!(in.buttons & 28)) t.a = t.body;
    if (m > 1) {
      x /= m;
      y /= m;
    }
  }
  if (in.buttons & 4)
    t.a = readAngle(in.aim);
  else if (in.buttons & 24)
    t.a = atan2f(sinf(t.a + ((in.buttons & 16) ? 0.16f : -0.16f)),
                 cosf(t.a + ((in.buttons & 16) ? 0.16f : -0.16f)));
  if ((in.buttons & 2) && !t.abilityCD && !t.emp) {
    switch (t.l.ability) {
      case 0:
        t.dash = 40;
        t.abilityCD = 300;
        break;
      case 1:
        t.shield = 90;
        t.abilityCD = 600;
        break;
      case 2:
        t.hp = std::min(maxHP(i), (int)t.hp + 40);
        t.abilityCD = 900;
        break;
      case 3:
        for (int j = 0; j < P; j++)
          if (enemy(i, j) && hypotf(t.x - tanks[j].x, t.y - tanks[j].y) < 80) tanks[j].emp = 90;
        t.abilityCD = 750;
        break;
      case 4:
        t.cloak = 120;
        t.abilityCD = 900;
        break;
      case 5:
        t.overdrive = 150;
        t.abilityCD = 600;
        break;
    }
  }
  float speed = c.speed * speedFactor(t.l) * (t.dash ? 2.1f : 1);
  if (clearTank(i, t.x + x * speed, t.y)) t.x += x * speed;
  if (clearTank(i, t.x, t.y + y * speed)) t.y += y * speed;
  if ((in.buttons & 1) && !t.fire && !t.emp) {
    t.cloak = 0;
    t.fire = t.overdrive ? std::max(1, w.cooldown / 2) : w.cooldown;
    for (int j = 0; j < w.pellets; j++)
      for (auto& b : shots)
        if (!b.life) {
          float a = t.a + (j - (w.pellets - 1) * .5f) * w.spread;
          float dx = cosf(a), dy = sinf(a);
          b = {t.x + dx * (c.radius + 3) * (t.l.gun == 8 ? -1 : 1),
               t.y + dy * (c.radius + 3) * (t.l.gun == 8 ? -1 : 1),
               dx * w.speed,
               dy * w.speed,
               (uint8_t)i,
               (uint8_t)(t.l.gun == 8   ? 240
                         : t.l.gun == 6 ? 9
                                        : 55),
               w.damage,
               t.l.gun};
          if (i == 0 && j == 0) kodeck.sound.beep(500 + t.l.gun * 200, 35, .18f);
          break;
        }
  }
}
// Grid BFS with wall clearance and line-of-sight; bounded memory, no dynamic allocation.
constexpr int NX = 19, NY = 11, NC = NX * NY;
struct Nav {
  float x = 0, y = 0;
  uint8_t ttl = 0;
};
Nav nav[P];
bool pathClear(float x, float y, float tx, float ty, int r) {
  int n = std::max(1, (int)ceilf(hypotf(tx - x, ty - y) / 5));
  for (int k = 1; k <= n; k++)
    if (blocked(x + (tx - x) * k / n, y + (ty - y) * k / n, r)) return false;
  return true;
}
void waypoint(int i, float tx, float ty, float& wx, float& wy) {
  auto& t = tanks[i];
  int r = classes[t.l.cls].radius;
  wx = tx;
  wy = ty;
  if (pathClear(t.x, t.y, tx, ty, r)) return;
  int16_t prev[NC], queue[NC];
  for (auto& v : prev) v = -1;
  int start = -1;
  float near = 1e9;
  for (int n = 0; n < NC; n++) {
    float x = 16 + n % NX * 16, y = 44 + n / NX * 16, d = hypotf(x - t.x, y - t.y);
    if (d < near && pathClear(t.x, t.y, x, y, r)) {
      near = d;
      start = n;
    }
  }
  if (start < 0) return;
  int head = 0, tail = 0;
  queue[tail++] = start;
  prev[start] = start;
  int best = start;
  float dist = 1e9;
  while (head < tail) {
    int n = queue[head++], x = n % NX, y = n / NX;
    float dx = 16 + x * 16, dy = 44 + y * 16, d = hypotf(dx - tx, dy - ty);
    if (d < dist) {
      dist = d;
      best = n;
    }
    const int sx[] = {1, -1, 0, 0}, sy[] = {0, 0, 1, -1};
    for (int k = 0; k < 4; k++) {
      int xx = x + sx[k], yy = y + sy[k];
      if (xx < 0 || xx >= NX || yy < 0 || yy >= NY) continue;
      int z = yy * NX + xx;
      if (prev[z] >= 0 || !pathClear(dx, dy, 16 + xx * 16, 44 + yy * 16, r)) continue;
      prev[z] = n;
      queue[tail++] = z;
    }
  }
  int step = best;
  while (step != start && prev[step] != start) step = prev[step];
  wx = 16 + step % NX * 16;
  wy = 44 + step / NX * 16;
}
Input bot(int i) {
  auto& t = tanks[i];
  int target = -1;
  float best = 10000;
  for (int j = 0; j < P; j++)
    if (enemy(i, j) && !tanks[j].cloak) {
      float d = hypotf(tanks[j].x - t.x, tanks[j].y - t.y);
      if (d < best) {
        best = d;
        target = j;
      }
    }
  if (target < 0) return {};
  float ax = tanks[target].x, ay = tanks[target].y, tx = ax, ty = ay;
  if (gameType == 2) {
    tx = zoneX[mapId];
    ty = zoneY[mapId];
  }
  if (gameType == 3) {
    int team = t.l.team, opp = 1 - team;
    if (carrier[opp] == i) {
      tx = flagX[team];
      ty = flagY;
    } else if (carrier[team] < P && on(carrier[team])) {
      tx = tanks[carrier[team]].x;
      ty = tanks[carrier[team]].y;
    } else if (carrier[opp] == 255) {
      tx = flagX[opp];
      ty = flagY;
    }
  }
  if (t.hp < maxHP(i) / 2)
    for (int k = 0; k < 3; k++)
      if ((pickupMask & (1 << k)) && hypotf(t.x - pickupX[k], t.y - pickupY[k]) < 65) {
        tx = pickupX[k];
        ty = pickupY[k];
        break;
      }
  auto& n = nav[i];
  if (!n.ttl || hypotf(n.x - t.x, n.y - t.y) < 7 || blocked(n.x, n.y, classes[t.l.cls].radius)) {
    waypoint(i, tx, ty, n.x, n.y);
    n.ttl = 12;
  } else
    --n.ttl;
  float a = atan2f(n.y - t.y, n.x - t.x), aim = atan2f(ay - t.y, ax - t.x);
  uint8_t btn = 4 | (pathClear(t.x, t.y, ax, ay, 1) ? 1 : 0);
  if (t.hp < maxHP(i) / 2 && (t.l.ability == 1 || t.l.ability == 2)) btn |= 2;
  if (hypotf(n.x - t.x, n.y - t.y) < 3) return {0, 0, btn, wireAngle(aim)};
  for (int j = 0; j < 9; j++) {
    float b = a + (j ? ((j % 2) ? 1 : -1) * ((j + 1) / 2) * .65f : 0);
    if (clearTank(i, t.x + cosf(b) * 8, t.y + sinf(b) * 8))
      return {(int8_t)(cosf(b) * 90), (int8_t)(sinf(b) * 90), btn, wireAngle(aim)};
  }
  return {0, 0, btn, wireAngle(aim)};
}
void damageTank(int owner, int j, int amount) {
  auto& t = tanks[j];
  if (t.shield) return;
  int damage = lroundf(amount * classes[t.l.cls].armor * armorFactor(t.l));
  t.hp = t.hp > damage ? t.hp - damage : 0;
  if (!t.hp) {
    if (pve()) {
      if (tanks[owner].score < 255) tanks[owner].score++;
      return;
    }
    for (auto& f : carrier)
      if (f == j) f = 255;
    auto& killer = tanks[owner];
    killer.score++;
    if (teams) {
      if (gameType == 1 && ++teamScore[killer.l.team] >= TARGET) winner = killer.l.team + 1;
    } else if (killer.score >= 5)
      winner = owner + 1;
    spawn(j);
  }
}
void explode(const Shot& b) {
  for (int j = 0; j < P; j++)
    if (enemy(b.owner, j)) {
      float d = hypotf(b.x - tanks[j].x, b.y - tanks[j].y);
      if (d < 32) damageTank(b.owner, j, (int)(b.damage * (1 - d / 48)));
    }
}
Input simulationInput(int i) {
#ifdef NEON_NATIVE
  if (i == 0) return bot(i);
#endif
  return i == 0                                ? localInput()
         : (mode == SOLO || (pve() && i >= 4)) ? bot(i)
         : millis() - seen[i] > 250            ? Input{}
                                               : inputs[i];
}
void bossAttack() {
  if (!boss(7) || !alive(7)) return;
  auto& t = tanks[7];
  if (++bossClock < (t.hp < 125 ? 40 : 75)) return;
  bossClock = 0;
  if (t.emp) return;
  for (int i = 0; i < 8; i++)
    for (auto& b : shots)
      if (!b.life) {
        float a = i * PI / 4 + wave * .2f, dx = cosf(a), dy = sinf(a);
        b = {t.x + dx * 17, t.y + dy * 17, dx * 4, dy * 4, 7, 48, 20, 0};
        break;
      }
}
void simulate() {
  if (winner || (pve() && intermission)) return;
  for (int i = 0; i < P; i++)
    if (alive(i)) moveTank(i, simulationInput(i));
  bossAttack();
  for (auto& b : shots) {
    if (!b.life) continue;
    if (!on(b.owner)) {
      b.life = 0;
      continue;
    }
    int steps = std::max(1, (int)ceilf(hypotf(b.vx, b.vy) / 3));
    for (int k = 0; k < steps && b.life; k++) {
      b.x += b.vx / steps;
      b.y += b.vy / steps;
      if (blocked(b.x, b.y, 1)) {
        int w = hitWall(b.x, b.y, 1);
        if (w >= 0) wallHP[w] = wallHP[w] > b.damage ? wallHP[w] - b.damage : 0;
        if (b.gun == 4 || b.gun == 9) explode(b);
        b.life = 0;
        break;
      }
      for (int j = 0; j < P; j++)
        if (enemy(b.owner, j) && hypotf(b.x - tanks[j].x, b.y - tanks[j].y) <
                                     classes[tanks[j].l.cls].radius + (b.gun == 8 ? 5 : 1)) {
          b.life = 0;
          if (b.gun == 4 || b.gun == 9 || b.gun == 8)
            explode(b);
          else {
            damageTank(b.owner, j, b.damage);
            if (b.gun == 5 && !winner)
              for (int z = 0; z < P; z++)
                if (z != j && enemy(b.owner, z) &&
                    hypotf(tanks[j].x - tanks[z].x, tanks[j].y - tanks[z].y) < 36) {
                  damageTank(b.owner, z, b.damage / 2);
                  break;
                }
          }
          break;
        }
    }
    if (b.life) b.life--;
    if (winner) break;
  }
}
void objectives() {
  if (winner) return;
  if (pve()) {
    bool friendly = false, hostile = false;
    for (int i = 0; i < 4; i++) friendly |= alive(i);
    for (int i = 4; i < 8; i++) hostile |= alive(i);
    if (!friendly) {
      winner = 2;
      return;
    }
    if (intermission) {
      if (!--intermission) startWave();
      return;
    }
    if (!hostile) {
      if (wave >= waveLimit()) {
        winner = 1;
        return;
      }
      intermission = 90;
      for (auto& b : shots) b = {};
      return;
    }
  }
  for (int k = 0; k < 3; k++) {
    if (!(pickupMask & (1 << k))) {
      if (pickupTimer[k] && !--pickupTimer[k]) pickupMask |= 1 << k;
      continue;
    }
    for (int i = 0; i < P; i++)
      if (alive(i)) {
        auto& t = tanks[i];
        if (t.hp < maxHP(i) && hypotf(t.x - pickupX[k], t.y - pickupY[k]) < 12) {
          t.hp = std::min(maxHP(i), (int)t.hp + 35);
          pickupMask &= ~(1 << k);
          pickupTimer[k] = 360;
          break;
        }
      }
  }
  if (gameType == 3) {
    for (auto& f : carrier)
      if (f < P && !on(f)) f = 255;
    for (int i = 0; i < P; i++)
      if (on(i)) {
        auto& t = tanks[i];
        int team = t.l.team, opp = 1 - team;
        if (carrier[opp] == i && carrier[team] == 255 && hypotf(t.x - flagX[team], t.y - flagY) < 12) {
          carrier[opp] = 255;
          if (++teamScore[team] >= 3) {
            winner = team + 1;
            return;
          }
        } else if (carrier[opp] == 255 && hypotf(t.x - flagX[opp], t.y - flagY) < 12)
          carrier[opp] = i;
      }
    return;
  }
  if (gameType != 2) return;
  uint8_t mask = 0;
  for (int i = 0; i < P; i++)
    if (on(i) && hypotf(tanks[i].x - zoneX[mapId], tanks[i].y - zoneY[mapId]) < 25)
      mask |= 1 << tanks[i].l.team;
  if (mask == 1 || mask == 2) {
    if (zoneOwner != mask) {
      zoneOwner = mask;
      zoneTicks = 0;
    }
    if (++zoneTicks >= 60) {
      zoneTicks = 0;
      if (++teamScore[mask - 1] >= TARGET) winner = mask;
    }
  } else {
    zoneOwner = 0;
    zoneTicks = 0;
  }
}
void label(int x, int y, const char* s, uint16_t c = WHITE, int z = 1) {
  auto& d = kodeck.screen;
  d.setTextSize(z);
  d.setTextColor(c);
  d.setCursor(x, y);
  d.print(s);
}
#include "Graphics.h"
void setup() {
  Serial.begin(115200);
  kodeck.begin();
  loadEngineering();
  loadMap();
  partyPin = kodeck.load("partyPin", 0) % 10000;
  kodeck.setFps(30);
  initGraphics();
  radioOK = transport.begin();
  build.cls = kodeck.load("class", 1) % 6;
  build.gun = kodeck.load("gun", 0) % 10;
  build.color = kodeck.load("color", 0) % 8;
  build.team = kodeck.load("team", 0) % 2;
  build.ability = kodeck.load("ability", 0) % 6;
  build.armor = kodeck.load("armor", 0) % 4;
  build.engine = kodeck.load("engine", 0) % 3;
  sanitize(build);
  xp = kodeck.load("xp", 0);
  matches = kodeck.load("matches", 0);
  wins = kodeck.load("wins", 0);
  kills = kodeck.load("kills", 0);
  credits = kodeck.load("credits", 0);
  owned = kodeck.load("owned", 0) & 255;
}
void loop() {
  receiveRadio();
  uint32_t now = millis();
  if (engineeringTick(now)) {
    kodeck.show();
    frameMeter.tick(millis());
    return;
  }
  Input in = localInput();
  int dir = in.y > 50 ? 1 : in.y < -50 ? -1 : 0;
  int edge = dir && !latch ? dir : 0;
  latch = dir;
  bool a = kodeck.pressed(BUTTON_A), back = kodeck.pressed(NEON_BUTTON_X),
       start = kodeck.pressed(NEON_BUTTON_Y);
  int lr = (kodeck.pressed(BUTTON_R) ? 1 : 0) - (kodeck.pressed(BUTTON_L) ? 1 : 0);
  int hd = in.x > 55 ? 1 : in.x < -55 ? -1 : 0;
  int he = hd && !horizontalLatch ? hd : 0;
  horizontalLatch = hd;
  if (!started && !dir && !lr) lr = he;
  if (mode == MENU) {
    if (kodeck.pressed(BUTTON_B)) {
      gameType = (gameType + 1) % GAME_COUNT;
      teams = gameType != 0;
    }
    menu = (menu + edge + 8) % 8;
    if (lr) mapId = (mapId + lr + MAP_COUNT) % MAP_COUNT;
    if (a) {
      if (menu == 0 && radioOK) enter(HOST);
      if (menu == 1 && radioOK) {
        enter(BROWSE);
        choice = 0;
      }
      if (menu == 2) enter(SOLO);
      if (menu == 3) {
        field = 0;
        enter(CONFIG);
      }
      if (menu == 4) enter(PROFILE);
      if (menu == 5) {
        shopChoice = 0;
        enter(SHOP);
      }
      if (menu == 6) {
        editWall = editField = 0;
        enter(EDITOR);
        mapId = 4;
      }
      if (menu == 7) {
        pinDigit = 0;
        enter(PINMENU);
      }
    }
  } else if (mode == EDITOR) {
    editField = (editField + edge + 4) % 4;
    if (a) editWall = (editWall + 1) % 6;
    if (lr) {
      Rect backup = maps[4][editWall];
      auto& w = maps[4][editWall];
      int* fields[] = {&w.x, &w.y, &w.w, &w.h};
      *fields[editField] += lr * 2;
      if (!validMap(maps[4]))
        w = backup;
      else
        ++mapRevision;
    }
    if (start) {
      saveMap();
      enter(MENU);
    }
    if (back) {
      loadMap();
      enter(MENU);
    }
  } else if (mode == PINMENU) {
    pinDigit = (pinDigit + edge + 4) % 4;
    if (a) pinDigit = (pinDigit + 1) % 4;
    if (lr) {
      int scale = 1;
      for (int j = 0; j < pinDigit; j++) scale *= 10;
      int digit = partyPin / scale % 10;
      partyPin = partyPin - digit * scale + ((digit + lr + 10) % 10) * scale;
    }
    if (start) {
      kodeck.save("partyPin", partyPin);
      joinPin = partyPin;
      enter(MENU);
    }
    if (back) enter(MENU);
  } else if (mode == CONFIG) {
    field = (field + edge + 7) % 7;
    if (lr || a) {
      int v = lr ? lr : 1;
      uint8_t* f[] = {&build.cls,     &build.gun,   &build.color, &build.team,
                      &build.ability, &build.armor, &build.engine};
      int n[] = {6, 10, 8, 2, 6, 4, 3};
      *f[field] = (*f[field] + v + n[field]) % n[field];
    }
    if (back || start) {
      kodeck.save("class", build.cls);
      kodeck.save("gun", build.gun);
      kodeck.save("color", build.color);
      kodeck.save("team", build.team);
      kodeck.save("ability", build.ability);
      kodeck.save("armor", build.armor);
      kodeck.save("engine", build.engine);
      enter(MENU);
    }
  } else if (mode == PROFILE) {
    if (back) enter(MENU);
  } else if (mode == SHOP) {
    shopChoice = (shopChoice + edge + 8) % 8;
    if (a && !(owned & (1u << shopChoice)) && credits >= shopPrices[shopChoice]) {
      credits -= shopPrices[shopChoice];
      owned |= 1u << shopChoice;
      kodeck.save("credits", credits);
      kodeck.save("owned", owned);
    }
    if (back) enter(MENU);
  } else if (mode == BROWSE) {
    choice = (choice + edge + 8) % 8;
    if (back)
      enter(MENU);
    else if (a && parties[choice].id && now - parties[choice].seen < 2500 && !(parties[choice].flags & 2) &&
             countPlayers(parties[choice].mask) < (parties[choice].game >= 4 ? 4 : P)) {
      auto p = parties[choice];
      enter(JOIN);
      joinPin = partyPin;
      hostId = p.id;
      session = p.session;
      mapId = p.map;
      gameType = p.game;
      lastRx = now;
    }
  } else if (back) {
    if (mode == HOST) handoff();
    enter(MENU);
  } else if (mode == HOST) {
    for (int i = 1; i < P; i++)
      if (on(i) && ids[i] && now - seen[i] > (started ? 20000u : 2500u)) {
        active &= ~(1 << i);
        readyMask &= ~(1 << i);
        ids[i] = lastSeq[i] = 0;
        inputs[i] = {};
      }
    if (!started) {
      if (lr) mapId = (mapId + lr + MAP_COUNT) % MAP_COUNT;
      if (kodeck.pressed(BUTTON_B)) {
        gameType = (gameType + 1) % GAME_COUNT;
        if (pve() && (active & 0xF0)) gameType = 0;
        teams = gameType != 0;
        readyMask = 0;
      }
      if (lr) readyMask = 0;
      if (start && countPlayers(active) >= 2 && ((readyMask | 1) & active) == active) {
        if (teams && !pve()) {
          int mask = 0;
          for (int i = 0; i < P; i++)
            if (on(i)) mask |= 1 << tanks[i].l.team;
          if (mask != 3) {
            for (int i = 1; i < P; i++)
              if (on(i)) {
                tanks[i].l.team = 1 - tanks[0].l.team;
                break;
              }
          }
        }
        if (gameType == 3) {
          int k = 0;
          for (int i = 0; i < P; i++)
            if (on(i)) tanks[i].l.team = k++ % 2;
        }
        started = true;
        ++roundId;
        resetMatch();
        lastStep = now;
      }
      if (now - lastAd >= 400) {
        lastAd = now;
        sendPacket(AD);
      }
    } else if (start && winner) {
      started = false;
      readyMask = 0;
      resetMatch();
    }
    if (started && now - lastStep >= 30) {
      lastStep = now;
      simulate();
      objectives();
    }
    if (now - lastTx >= 50) {
      lastTx = now;
      sendPacket(STATE);
    }
  } else if (mode == JOIN) {
    if (!started && mapId == 4 && kodeck.pressed(BUTTON_L) && kodeck.held(BUTTON_R)) saveMap();
    if (!started && start) localReady = !localReady;
    if (started) localReady = false;
    if (now - lastRx > 20000)
      enter(BROWSE);
    else if (now - lastTx >= (!mySlot || now - lastRx > 1500 ? 250 : 33)) {
      lastTx = now;
      sendPacket(mySlot && now - lastRx <= 1500 ? CONTROL : HELLO, hostId);
    }
  } else if (mode == SOLO) {
    if (winner && start) {
      mapId = (mapId + 1) % MAP_COUNT;
      ++roundId;
      resetMatch();
    }
    if (now - lastStep >= 30) {
      lastStep = now;
      simulate();
      objectives();
    }
  }
  if (started && winner && on(mySlot) && !rewarded && roundId != rewardRound) {
    rewarded = true;
    rewardRound = roundId;
    bool won = teams ? winner == tanks[mySlot].l.team + 1 : winner == mySlot + 1;
    matches++;
    wins += won;
    kills += tanks[mySlot].score;
    xp += 50 + tanks[mySlot].score * 25 + (won ? 100 : 0);
    credits += 20 + tanks[mySlot].score * 10 + (won ? 50 : 0);
    kodeck.save("xp", xp);
    kodeck.save("matches", matches);
    kodeck.save("wins", wins);
    kodeck.save("kills", kills);
    kodeck.save("credits", credits);
  }
  if (started && on(mySlot)) {
    auto& t = tanks[mySlot];
    if (t.hp < oldHP) kodeck.sound.noise(65, .3f);
    if (t.score > oldScore) kodeck.sound.slide(500, 1400, 130, .4f);
    oldHP = t.hp;
    oldScore = t.score;
  }
  draw();
  if (started) drawFpsOverlay();
  kodeck.show();
  frameMeter.tick(millis());
}
