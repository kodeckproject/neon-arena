# NEON ARENA ULTIMATE v0.9.1

[![Build](https://github.com/kodeckproject/neon-arena/actions/workflows/compile.yml/badge.svg)](https://github.com/kodeckproject/neon-arena/actions/workflows/compile.yml)

A multiplayer tank arena for [Kodeck](https://kodeck.tech), the ESP32-S3 handheld console for learning to program. Written for up to eight players: consoles connect directly over ESP-NOW without a router, or over a local network together with a desktop client.

Everything is in the `NeonArenaUltimate` folder (Arduino IDE needs the sketch folder to have the same name as the `.ino` file). The commands below are run from that folder.

## v0.9.1 — Engineering update

Complete source tree of the current NEON09 game, including the console firmware, native LAN host, Python desktop client, map editor, browser gateway and assets. This update adds local engineering tools and a persistent in-game FPS checkbox. No game modes or L/R controls have been removed. The wire protocol is unchanged (198 bytes per page, 202 bytes including UDP sender prefix); v0.8/NEON08 is not compatible.

## Kodeck

Open `NeonArenaUltimate/NeonArenaUltimate.ino` in Arduino IDE. Install the [Kodeck library](https://github.com/kodeckproject/kodeck-library) (release 0.1.0 or the newest code) and LovyanGFX. Default transport is ESP-NOW; same game protocol on all peers. No firmware binary is provided.

Board settings (Tools menu):
- Board: ESP32S3 Dev Module
- Flash Size: 16MB
- **Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)**. Required: the game is about 2.2 MB, and with the default scheme Arduino IDE stops with "Sketch too big".
- PSRAM: OPI PSRAM
- USB CDC On Boot: Enabled

A = fire / select; B = ability / cycle mode in main menu; X = back; Y = save / start / ready. L/R = independent turret rotation during battle and change parameters in menus. Horizontal stick can also change menu parameters when L/R are not fitted. Vertical stick selects fields. A cycles the selected garage field. On Kodeck the buttons are A, B, X and Y in a diamond like an Xbox pad (Y top, B right, A bottom, X left). The game uses X=`BUTTON_SELECT` and Y=`BUTTON_START`, which in the Kodeck library are the same buttons as `BUTTON_X` and `BUTTON_Y`; if physical labels are reversed, define `NEON_BUTTON_X BUTTON_START` and `NEON_BUTTON_Y BUTTON_SELECT` in the sketch before including Game.h. Independent aim using L/R remains present; auto aim and a long-press battle exit are not part of this engineering patch.

### Engineering menu

1. In the main menu hold X+Y for 1.2 s, then release both buttons.
2. First page: press A on the **Show FPS in game** checkbox. The value is persisted via Kodeck.save("showfps", 0/1) and restored at startup. Default OFF.
3. Hold Y for 0.9 s to cycle through five pages. Hold X for 0.9 s to exit. Short button presses are visible on the input page; no L/R needed.

Pages:
- Performance: persistent FPS checkbox, measured local FPS, average frame duration including frame pacing, uptime. FPS uses a rolling measurement window of at least 500 ms over completed `kodeck.show()` calls, not the configured target. Overlay appears in bottom right of the battle HUD, including results, only when enabled. The first reading needs a measurement window.
- Input: A/B/X/Y/L/R states, stick values and position, touch coordinates and crosshair (when detected by SDK).
- Display: RGB color bars, grayscale, six solid-color panels and a pixel pattern. A advances pattern. Test panels are inset so navigation remains visible.
- System: free/minimum heap, free/total PSRAM, flash size, battery voltage and estimated percentage, USB power, sound status. A plays tone; B plays sweep.
- Radio: transport, initialization, local ID, packet TX attempts / API failures, RX count, payload size, SDK peer/queue-drop counts in ESP-NOW. A resets local counters only. TX API success does not confirm delivery. RTT and RF packet-loss percentage are not measured. Counters track application packets (not internal SDK discovery beacons).

The pages run on the Kodeck test bench (1 Dec 2026). The host-side stub returns no fabricated battery/heap values. Engineering mode is only entered from the main menu.

### First test on the console

1. Upload with the board settings above.
2. Engineering menu, Performance page: switch on **Show FPS in game**, then play a Survival match against bots and note the FPS (target 30).
3. Input page: every button, the stick and touch.
4. Display page: colour bars. Negative colours or red shown as blue mean the screen settings in `KodeckConfig.h` of the Kodeck library need changing.
5. System page: PSRAM total (about 8 MB), battery voltage, A and B for sound.
6. Two consoles: start a 1 v 1 game and watch the Radio page counters (TX, RX, drops) on both.

## Gameplay

Six chassis, ten weapons, six skills, four armor types, three engines, eight colors, local profile and badge store. Eight combat slots, 48 projectile slots, four built-in maps plus one custom arena. Six modes: 0 FFA, 1 Team, 2 Domination, 3 CTF, 4 Survival (five waves), 5 Boss Rush (three waves). PvE uses up to four allied slots and four AI slots. Destructible cover, pickups, dedicated hull/boss artwork, independent turret direction and heuristic grid-based bot navigation.

Custom arena: select MAP EDITOR; A cycles wall, stick up/down selects X/Y/W/H, L/R or horizontal stick edits by two pixels; Y saves, X reloads saved map. Six rectangles; geometry is validated against boundaries, other walls and protected zones. Geometry travels in matching state pages. In JOIN lobby on custom map, L+R saves received map to console. Desktop editor: `python3 desktop/map_editor.py`.

Private party PIN: menu PARTY PIN, A or vertical stick selects digit, L/R or horizontal stick changes it, Y saves. 0000 = open. Guests set same PIN before joining. PIN is not cryptographic security. Short disconnects can rejoin with same sender ID; planned host departure can nominate a compatible Kodeck to start a **new lobby**, not preserve a live match. Unexpected host failure still requires a new party.

## LAN / native desktop

For UDP on console add these before the include in the sketch:
```cpp
#define NEON_USE_UDP 1
#define NEON_WIFI_SSID "your network"
#define NEON_WIFI_PASSWORD "your password"
#include "Game.h"
```
Same IPv4 LAN, UDP port 42725, no client isolation. No automatic ESP-NOW/UDP bridging. Do not publish credentials or expose UDP to Internet. Desktop requires Python 3 + Tkinter; native host requires C++17 and POSIX sockets (Linux tested, macOS untested).
```sh
sh desktop/native/build.sh
NEON_BROADCAST=127.255.255.255 ./desktop/native/neon-host 0 3 2
# second terminal
python3 desktop/player.py --broadcast 127.255.255.255
```
Arguments: map 0..4, mode 0..5, minimum occupied slots (2..8 PvP or 2..4 PvE). Slot 1 is server AI. For physical LAN use the actual subnet broadcast. Optional host environment: NEON_MAP=maps/example.arena (custom map); NEON_PIN=1234; NEON_SERIES=3; NEON_RESULTS=results.jsonl (server-side results). Native host source provided, no compiled executable in archive.

## Browser gateway (experimental)

```sh
python3 -m pip install -r web/requirements.txt
python3 web/gateway.py
```
Open http://127.0.0.1:8080 with native host running on loopback. WebSocket bridge validates input and accepts browser keyboard/touch controls, with temporary reconnect sessions; leaderboard reads server-side JSONL results. This is a browser/mobile-web client, not native Android/iOS. Non-loopback binding requires TLS and a shared NEON_ACCESS_KEY of at least 16 characters, or configure a TLS reverse proxy to a loopback gateway. No public deployment, full account authentication, anti-cheat audit or Internet performance validation is provided. Stable identity across independent sessions and seamless migration remain future work.

## Verification of engineering update

```sh
sh desktop/native/build.sh
c++ -std=c++17 -O2 -Idesktop/native tests/engineering_test.cpp -o /tmp/neon-eng && /tmp/neon-eng
c++ -std=c++17 -O2 -Idesktop/native tests/core_test.cpp -o /tmp/neon-core && /tmp/neon-core
c++ -std=c++17 -O2 -Idesktop/native tests/pve_test.cpp -o /tmp/neon-pve && /tmp/neon-pve
python3 tests/pages_test.py
python3 tests/lan_test.py
python3 tests/eight_player_test.py
python3 tests/pve_lan_test.py
```
All above passed in Linux, using simulated Kodeck API for local tests and real loopback UDP for networking. The old LAN test expected NEON08 packet size and was updated to NEON09.

Console build, 1 Dec 2026: compiled with the ESP32 Arduino core 3.3.13, the Kodeck library (newest code) and LovyanGFX 1.3.1, no errors or warnings; 2,198,291 bytes, 69 % of the 3 MB app partition. The C++ source was then reformatted with clang-format (style in `.clang-format`); the compiled program is the same apart from the build time stamp. The game runs on the Kodeck test bench (1 Dec 2026). The map and wall colours on the console were fixed on 2 Dec 2026: the art in `Assets.h` is plain RGB565, so the arena sprite and the screen use `setSwapBytes(true)`. Not yet done: a multi-console radio test and a browser end-to-end rerun. Future: true account auth, native mobile apps, seamless host migration, advanced progression, auto-aim and adjustable graphics quality.

## License

MIT, see [LICENSE](LICENSE).
