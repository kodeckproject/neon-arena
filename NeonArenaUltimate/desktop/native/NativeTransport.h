#pragma once
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <cstring>
#include <cstdlib>
class ArenaTransport {
  int fd = -1;
  uint32_t identity = 0;
  sockaddr_in dest{};

 public:
  ~ArenaTransport() {
    if (fd >= 0) close(fd);
  }
  bool begin() {
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return false;
    int one = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one) < 0 ||
        setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &one, sizeof one) < 0 || fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
      return false;
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_port = htons(42725);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(fd, (sockaddr*)&local, sizeof local) < 0) return false;
    dest.sin_family = AF_INET;
    dest.sin_port = local.sin_port;
    const char* addr = std::getenv("NEON_BROADCAST");
    if (inet_pton(AF_INET, addr ? addr : "255.255.255.255", &dest.sin_addr) != 1) return false;
    identity = esp_random() | 1;
    return true;
  }
  uint32_t id() { return identity; }
  template <class T>
  bool send(const T& p) {
    uint8_t data[sizeof(T) + 4];
    memcpy(data, &identity, 4);
    memcpy(data + 4, &p, sizeof p);
    return sendto(fd, data, sizeof data, 0, (sockaddr*)&dest, sizeof dest) == sizeof data;
  }
  template <class T>
  bool receive(T& p, uint32_t* from) {
    uint8_t data[1024];
    for (int i = 0; i < 32; i++) {
      auto n = recv(fd, data, sizeof data, 0);
      if (n < 0) return false;
      if (n != sizeof(T) + 4) continue;
      memcpy(from, data, 4);
      memcpy(&p, data + 4, sizeof p);
      return true;
    }
    return false;
  }
};
ArenaTransport transport;
