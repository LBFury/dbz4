#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace rex {
class Runtime;
}

namespace rb1 {

struct VirtualAfsEntry {
  uint64_t offset = 0;
  uint64_t size = 0;
  std::filesystem::path relative_path;
  // May have texts that are changed when read.
  bool texts = false;
};

struct VirtualAfsChanges;

struct VirtualAfsValidation {
  bool ok = false;
  std::string message;
};

// Provides the byte stream expected by a CRI AFS reader while storing the
// content as normal files. A file-I/O hook can own one instance per opened
// st_pack_*.afs path and forward ReadFile/SetFilePointer calls to it.
class VirtualAfs {
 public:
  static VirtualAfs Open(const std::filesystem::path& directory);
  static VirtualAfsValidation ValidateAssetTree(const std::filesystem::path& game_root);

  [[nodiscard]] bool valid() const { return valid_; }
  [[nodiscard]] uint64_t size() const { return archive_size_; }

  // Reads exactly `length` bytes, synthesizing zero-filled AFS alignment gaps.
  // It returns false for a range outside the virtual archive or an unreadable
  // extracted resource.
  bool Read(uint64_t offset, void* destination, size_t length) const;

 private:
  std::filesystem::path directory_;
  std::vector<uint8_t> header_;
  std::vector<uint8_t> footer_;
  std::vector<VirtualAfsEntry> entries_;
  std::shared_ptr<VirtualAfsChanges> changes_;
  uint64_t footer_offset_ = 0;
  uint64_t archive_size_ = 0;
  bool valid_ = false;
};

// Replaces the standard game-data device with a host-directory device that
// intercepts only the four AFS paths. All other game: and d: paths keep their
// normal ReXGlue host-file behavior.
bool InstallDirectoryAfsOverlay(rex::Runtime& runtime, const std::filesystem::path& game_root);

}  // namespace rb1
