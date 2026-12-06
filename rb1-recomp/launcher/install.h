// Installation of the files of the game from the user's ISO (Xbox 360, Europe).
#pragma once

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>

namespace launcher {

// A task of a worker thread, followed by the window.
class Task {
 public:
  std::atomic<float> fraction{0.0f};
  std::atomic<bool> running{false};
  std::atomic<bool> finished{false};
  std::atomic<bool> failed{false};

  void SetStage(const std::string& text) {
    std::lock_guard<std::mutex> lock(mutex_);
    stage_ = text;
  }
  std::string Stage() {
    std::lock_guard<std::mutex> lock(mutex_);
    return stage_;
  }
  void Fail(const std::string& text) {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      error_ = text;
    }
    failed = true;
  }
  std::string Error() {
    std::lock_guard<std::mutex> lock(mutex_);
    return error_;
  }

 private:
  std::mutex mutex_;
  std::string stage_;
  std::string error_;
};

// Whether game_dir/assets has the files of the game.
bool GameInstalled(const std::filesystem::path& game_dir);

// Prepares game_dir/assets from the ISO (runs in the calling thread).
void InstallFromIso(const std::filesystem::path& iso, const std::filesystem::path& game_dir,
                    Task& task);

}  // namespace launcher
