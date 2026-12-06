// Small platform layer of the launcher: paths, programs and processes (no console windows).
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace launcher {

namespace fs = std::filesystem;

// The texts are in Spanish or English, as the system.
void SetSpanish(bool spanish);
bool Spanish();
inline std::string L(const char* spanish, const char* english) {
  return Spanish() ? spanish : english;
}

fs::path ExePath();
inline fs::path ExeDir() { return ExePath().parent_path(); }

std::string ToUtf8(const fs::path& path);
fs::path FromUtf8(const std::string& text);

// Full path of a program of the system (curl, tar, ffmpeg...), or empty if it isn't there.
std::string FindProgram(const std::string& name);

// Runs a program and waits for it. Its exit code, or -1 if it couldn't start. Its standard output
// goes to *output when given.
int Run(const std::vector<std::string>& args, std::string* output = nullptr);

// Starts a program that keeps running after this one ends.
bool Start(const std::vector<std::string>& args);

// A program running in the background (a download).
class Process {
 public:
  Process() = default;
  Process(const Process&) = delete;
  Process& operator=(const Process&) = delete;
  ~Process();
  bool Start(const std::vector<std::string>& args);
  // Whether it ended (and its exit code), without waiting.
  bool Finished(int* exit_code);
  void Kill();

 private:
  void* handle_ = nullptr;
  int64_t pid_ = 0;
};

int64_t CurrentPid();
// Waits until the process ends (or a few minutes, in case it hangs).
void WaitForPid(int64_t pid);

}  // namespace launcher
