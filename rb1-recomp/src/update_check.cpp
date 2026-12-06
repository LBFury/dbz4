#include "update_check.h"

#include <cstdlib>
#include <filesystem>
#include <string>

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <sys/wait.h>
#include <unistd.h>
#endif

REXCVAR_DEFINE_BOOL(check_for_updates, true, "General",
                    "When the game opens, look for a newer version of the port on GitHub");

namespace rb1 {

namespace {

// rb1-launcher returns this when the user chose to update now.
constexpr int kUpdateAccepted = 10;

// Whether the files of the game are installed where the game looks for them.
bool HasGameData(const std::filesystem::path& folder) {
  std::error_code error;
  for (const std::filesystem::path& root :
       {folder, folder.parent_path(), folder.parent_path().parent_path()}) {
    if (std::filesystem::is_directory(root / "assets" / "data" / "X360" / "boot", error)) return true;
  }
  return false;
}

// Opens the launcher without waiting for it (it prepares the game from the ISO).
void StartLauncher(const std::filesystem::path& launcher) {
#if defined(_WIN32)
  std::wstring line = L"\"" + launcher.wstring() + L"\"";
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION info = {};
  if (CreateProcessW(launcher.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr,
                     launcher.parent_path().c_str(), &startup, &info)) {
    CloseHandle(info.hThread);
    CloseHandle(info.hProcess);
  }
#else
  const std::string path = launcher.string();
  const pid_t child = fork();
  if (child == 0) {
    setsid();
    if (fork() == 0) {
      execl(path.c_str(), path.c_str(), static_cast<char*>(nullptr));
    }
    _exit(0);
  }
  if (child > 0) {
    int status = 0;
    while (waitpid(child, &status, 0) < 0 && errno == EINTR) {
    }
  }
#endif
}

int RunLauncher(const std::filesystem::path& launcher) {
#if defined(_WIN32)
  std::wstring line = L"\"" + launcher.wstring() + L"\" --check-update --game-pid " +
                      std::to_wstring(GetCurrentProcessId());
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION info = {};
  if (!CreateProcessW(launcher.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr,
                      launcher.parent_path().c_str(), &startup, &info)) {
    return -1;
  }
  WaitForSingleObject(info.hProcess, INFINITE);
  DWORD code = 0;
  GetExitCodeProcess(info.hProcess, &code);
  CloseHandle(info.hThread);
  CloseHandle(info.hProcess);
  return int(code);
#else
  const std::string path = launcher.string();
  const std::string pid = std::to_string(getpid());
  const pid_t child = fork();
  if (child < 0) return -1;
  if (child == 0) {
    execl(path.c_str(), path.c_str(), "--check-update", "--game-pid", pid.c_str(),
          static_cast<char*>(nullptr));
    _exit(127);
  }
  int status = 0;
  while (waitpid(child, &status, 0) < 0 && errno == EINTR) {
  }
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

}  // namespace

void OfferUpdateBeforeStart() {
  const std::filesystem::path folder = rex::filesystem::GetExecutableFolder();
  std::error_code error;
  if (!std::filesystem::exists(folder / "version.json", error)) return;
#if defined(_WIN32)
  const std::filesystem::path launcher = folder / "rb1-launcher.exe";
#else
  const std::filesystem::path launcher = folder / "rb1-launcher";
#endif
  if (!std::filesystem::exists(launcher, error)) return;
  if (!HasGameData(folder)) {
    // Opened before preparing the game: the launcher asks for the ISO.
    REXLOG_INFO("The files of the game aren't installed: opening rb1-launcher");
    StartLauncher(launcher);
    std::_Exit(0);
  }
  if (!REXCVAR_GET(check_for_updates)) return;
  const int code = RunLauncher(launcher);
  if (code == kUpdateAccepted) {
    REXLOG_INFO("Update accepted: the game closes so that rb1-launcher installs it");
    std::_Exit(0);
  }
}

}  // namespace rb1
