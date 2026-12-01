// LAN host for Linux/macOS, reuses the firmware's actual combat simulation and protocol.
#define NEON_NATIVE 1
#include "../../Game.h"
#include <chrono>
#include <thread>
#include <csignal>
#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <map>
volatile std::sig_atomic_t running = 1;
void stop(int) {
  running = 0;
}
int main(int argc, char** argv) {
  if (argc > 4) {
    std::cerr << "usage: neon-host [map 0-4] [mode 0=FFA 1=TEAM 2=DOMINATION 3=CTF 4=SURVIVAL 5=BOSS_RUSH] "
                 "[min slots 2-8]\n";
    return 2;
  }
  int m = argc > 1 ? atoi(argv[1]) : 0, g = argc > 2 ? atoi(argv[2]) : 0;
  if (m < 0 || m >= MAP_COUNT || g < 0 || g >= GAME_COUNT) return 2;
  int minSlots = argc > 3 ? atoi(argv[3]) : 2;
  if (minSlots < 2 || minSlots > (g >= 4 ? 4 : P)) return 2;
  if (const char* path = std::getenv("NEON_MAP")) {
    std::ifstream f(path);
    Rect rs[6];
    for (auto& w : rs)
      if (!(f >> w.x >> w.y >> w.w >> w.h)) {
        std::cerr << "Bad custom map file\n";
        return 2;
      }
    std::string extra;
    if (f >> extra || !validMap(rs)) {
      std::cerr << "Invalid custom map\n";
      return 2;
    }
    memcpy(maps[4], rs, sizeof rs);
    m = 4;
  }
  if (const char* pin = std::getenv("NEON_PIN")) {
    int n = atoi(pin);
    if (n < 0 || n > 9999) return 2;
    partyPin = n;
  }
  int series = 0;
  if (const char* v = std::getenv("NEON_SERIES")) series = atoi(v);
  if (series < 0 || series > 20) return 2;
  std::map<uint32_t, int> points;
  int teamPoints[2] = {};
  bool seriesDone = false;
  const char* results = std::getenv("NEON_RESULTS");
  radioOK = transport.begin();
  if (!radioOK) {
    std::cerr << "UDP init failed\n";
    return 1;
  }
  mapId = m;
  gameType = g;
  build = {1, 0, 3, 0, 0, 0, 0};
  enter(HOST);
  std::signal(SIGINT, stop);
  std::signal(SIGTERM, stop);
  std::cout << "NEON09 host " << std::hex << transport.id() << std::dec << " | " << mapNames[m] << " | "
            << gameNames[g] << " | P1 is AI\n"
            << std::flush;
  using namespace std::chrono;
  auto next = steady_clock::now();
  uint32_t ended = 0;
  bool endPending = false;
  while (running) {
    receiveRadio();
    uint32_t now = millis();
    for (int i = 1; i < P; i++)
      if (on(i) && ids[i] && now - seen[i] > (started ? 20000u : 2500u)) {
        active &= ~(1 << i);
        readyMask &= ~(1 << i);
        ids[i] = lastSeq[i] = 0;
        inputs[i] = {};
      }
    if (!started) {
      if (now - lastAd >= 400) {
        lastAd = now;
        sendPacket(AD);
      }
      if (countPlayers(active) >= minSlots && ((readyMask | 1) & active) == active) {
        if (teams && !pve()) {
          int mask = 0;
          for (int i = 0; i < P; i++)
            if (on(i)) mask |= 1 << tanks[i].l.team;
          if (mask != 3)
            for (int i = 1; i < P; i++)
              if (on(i)) {
                tanks[i].l.team = 1 - tanks[0].l.team;
                break;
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
        std::cout << "Round " << roundId << " started\n" << std::flush;
      }
    } else if ((pve() ? humans() : countPlayers(active)) < 2) {
      started = false;
      readyMask = 0;
      resetMatch();
      endPending = false;
    } else if (!winner) {
      simulate();
      objectives();
    } else if (!endPending) {
      endPending = true;
      ended = now;
      std::cout << "Winner " << (int)winner << "\n" << std::flush;
      if (teams) {
        if (++teamPoints[winner - 1] >= series && series) seriesDone = true;
      } else {
        uint32_t id = ids[winner - 1];
        if (++points[id] >= series && series) seriesDone = true;
      }
      if (results) {
        std::ofstream f(results, std::ios::app);
        f << "{\"time\":" << std::time(nullptr) << ",\"session\":" << session << ",\"round\":" << roundId
          << ",\"mode\":" << (int)gameType << ",\"winner\":" << (int)winner << ",\"players\":[";
        bool first = true;
        for (int i = 1; i < P; i++)
          if (on(i) && ids[i]) {
            if (!first) f << ",";
            first = false;
            f << "{\"id\":" << ids[i] << ",\"kills\":" << (int)tanks[i].score
              << ",\"win\":" << (teams ? winner == tanks[i].l.team + 1 : winner == i + 1) << "}";
          }
        f << "]}\n";
      }
      if (seriesDone) std::cout << "SERIES COMPLETE\n" << std::flush;
    } else if (now - ended >= 5000 && !seriesDone) {
      started = false;
      readyMask = 0;
      resetMatch();
      endPending = false;
    }
    if (now - lastTx >= 50) {
      lastTx = now;
      sendPacket(STATE);
    }
    next += milliseconds(33);
    if (next < steady_clock::now() - milliseconds(100)) next = steady_clock::now();
    std::this_thread::sleep_until(next);
  }
  return 0;
}
