#include "discord_presence.h"

#include <rex/cvar.h>
#include <rex/logging.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#else
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif

// "Dragon Ball: Raging Blast", the Discord application of the port.
REXCVAR_DEFINE_STRING(discord_app_id, "1578131608823795733", "Online",
                      "Discord application shown as the game being played (empty: none)");

namespace rb1 {
namespace {

// The local IPC of the Discord client: frames of an opcode and a length (little endian) and JSON.
constexpr uint32_t kHandshake = 0;
constexpr uint32_t kFrame = 1;

class Connection {
 public:
  ~Connection() { Close(); }

  bool Open() {
    for (int i = 0; i < 10; ++i) {
#if defined(_WIN32)
      const std::wstring name = L"\\\\.\\pipe\\discord-ipc-" + std::to_wstring(i);
      pipe_ = CreateFileW(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0,
                          nullptr);
      if (pipe_ != INVALID_HANDLE_VALUE) {
        return true;
      }
#else
      // The socket is in the runtime folder, also in those of the Flatpak and Snap packages.
      std::vector<std::string> folders;
      for (const char* variable : {"XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP"}) {
        if (const char* value = std::getenv(variable)) {
          folders.push_back(value);
        }
      }
      folders.push_back("/tmp");
      for (const std::string& folder : folders) {
        for (const char* sub : {"", "/app/com.discordapp.Discord", "/snap.discord"}) {
          const std::string path = folder + sub + "/discord-ipc-" + std::to_string(i);
          sockaddr_un address = {};
          address.sun_family = AF_UNIX;
          if (path.size() >= sizeof(address.sun_path)) {
            continue;
          }
          std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
          socket_ = socket(AF_UNIX, SOCK_STREAM, 0);
          if (socket_ >= 0 &&
              connect(socket_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0) {
            return true;
          }
          Close();
        }
      }
#endif
    }
    return false;
  }

  void Close() {
#if defined(_WIN32)
    if (pipe_ != INVALID_HANDLE_VALUE) {
      CloseHandle(pipe_);
      pipe_ = INVALID_HANDLE_VALUE;
    }
#else
    if (socket_ >= 0) {
      close(socket_);
      socket_ = -1;
    }
#endif
  }

  bool Send(uint32_t opcode, const std::string& json) {
    std::vector<uint8_t> frame(8 + json.size());
    const uint32_t length = uint32_t(json.size());
    for (int i = 0; i < 4; ++i) {
      frame[i] = uint8_t(opcode >> (8 * i));
      frame[4 + i] = uint8_t(length >> (8 * i));
    }
    std::memcpy(frame.data() + 8, json.data(), json.size());
    return Write(frame.data(), frame.size());
  }

  // Waits for a frame; false when the connection closes.
  bool Receive(std::string* json) {
    uint8_t header[8];
    if (!Read(header, 8)) {
      return false;
    }
    const uint32_t length = uint32_t(header[4]) | uint32_t(header[5]) << 8 |
                            uint32_t(header[6]) << 16 | uint32_t(header[7]) << 24;
    if (length > (1u << 20)) {
      return false;
    }
    json->resize(length);
    return Read(reinterpret_cast<uint8_t*>(json->data()), length);
  }

 private:
  bool Write(const uint8_t* data, size_t size) {
#if defined(_WIN32)
    DWORD written = 0;
    return WriteFile(pipe_, data, DWORD(size), &written, nullptr) && written == size;
#else
    while (size) {
      const ssize_t sent = send(socket_, data, size, MSG_NOSIGNAL);
      if (sent <= 0) {
        return false;
      }
      data += sent;
      size -= size_t(sent);
    }
    return true;
#endif
  }

  bool Read(uint8_t* data, size_t size) {
    while (size) {
#if defined(_WIN32)
      DWORD received = 0;
      if (!ReadFile(pipe_, data, DWORD(size), &received, nullptr) || !received) {
        return false;
      }
#else
      const ssize_t received = recv(socket_, data, size, 0);
      if (received <= 0) {
        return false;
      }
#endif
      data += received;
      size -= size_t(received);
    }
    return true;
  }

#if defined(_WIN32)
  HANDLE pipe_ = INVALID_HANDLE_VALUE;
#else
  int socket_ = -1;
#endif
};

uint32_t ProcessId() {
#if defined(_WIN32)
  return GetCurrentProcessId();
#else
  return uint32_t(getpid());
#endif
}

void Run(std::string app_id) {
  const int64_t start = std::chrono::duration_cast<std::chrono::seconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();
  bool logged = false;
  for (;;) {
    Connection connection;
    std::string reply;
    if (connection.Open() &&
        connection.Send(kHandshake, "{\"v\":1,\"client_id\":\"" + app_id + "\"}") &&
        connection.Receive(&reply) && reply.find("\"READY\"") != std::string::npos) {
      // The game, since it started.
      const std::string activity =
          "{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"1\",\"args\":{\"pid\":" +
          std::to_string(ProcessId()) + ",\"activity\":{\"timestamps\":{\"start\":" +
          std::to_string(start) + "}}}}";
      if (connection.Send(kFrame, activity)) {
        REXLOG_INFO("Discord: showing the game in the activity");
        logged = false;
        // Until Discord closes.
        while (connection.Receive(&reply)) {
        }
      }
    } else if (!logged) {
      logged = true;
      REXLOG_INFO("Discord: not running (or the application {} is unknown), retrying later",
                  app_id);
    }
    connection.Close();
    std::this_thread::sleep_for(std::chrono::seconds(20));
  }
}

}  // namespace

void StartDiscordPresence() {
  std::string app_id = REXCVAR_GET(discord_app_id);
  if (app_id.empty() || app_id.find_first_not_of("0123456789") != std::string::npos) {
    return;
  }
  std::thread(Run, std::move(app_id)).detach();
}

}  // namespace rb1
