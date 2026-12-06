// Updates from the releases of the GitHub repository of the port.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "install.h"

namespace launcher {

// version.json, written by tools/make_release.py next to the game.
struct VersionInfo {
  std::string version;
  std::string package;  // windows, linux or steamos.
  std::string repo;     // owner/name on GitHub.
};
bool ReadVersionInfo(const std::filesystem::path& dir, VersionInfo& info);

struct Release {
  std::string version;
  std::string title;
  std::string notes;  // One or two lines.
  std::string asset_name;
  std::string asset_url;
  uint64_t asset_size = 0;
};

// Whether a newer release with a package for this system is published. When it couldn't be
// checked (no connection, private repository...), false with the reason in error.
bool FindUpdate(const VersionInfo& current, Release& release, std::string& error);

// < 0, 0 or > 0 (numbers separated by dots, an optional leading v).
int CompareVersions(const std::string& a, const std::string& b);

struct UpdateRequest {
  std::string url;
  std::string name;
  std::string version;
  uint64_t size = 0;
  int64_t wait_pid = 0;
  // What to open when it ends: "game", "launcher" or nothing.
  std::string then;
};

// Downloads the package and replaces the files of the game (not assets, userdata, logs nor an
// existing rb1.toml). Runs in the calling thread.
void RunUpdate(const UpdateRequest& request, Task& task);

// The command that starts the game.
std::vector<std::string> GameCommand(const std::filesystem::path& dir);

// Removes what a previous update left (files in use replaced on Windows).
void CleanOldFiles(const std::filesystem::path& dir);

}  // namespace launcher
