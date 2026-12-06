#include "virtual_afs.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <span>
#include <sstream>
#include <string_view>

#include <rex/filesystem/device.h>
#include <rex/filesystem/devices/host_path_device.h>
#include <rex/filesystem/devices/null_device.h>
#include <rex/filesystem/entry.h>
#include <rex/filesystem/file.h>
#include <rex/filesystem/vfs.h>
#include <rex/chrono/clock.h>
#include <rex/logging.h>
#include <rex/perf/counter.h>
#include <rex/runtime.h>

#include "online_texts.h"

namespace rb1 {
using rex::X_STATUS;

// The files changed when read, by their offset in the archive, empty if they stay as they are.
struct VirtualAfsChanges {
  std::mutex mutex;
  std::map<uint64_t, std::vector<uint8_t>> files;
};

namespace {

constexpr std::string_view kManifestName = ".afs-manifest.tsv";
constexpr std::string_view kHeaderName = ".afs-header.bin";
constexpr std::string_view kFooterName = ".afs-footer.bin";

#ifdef REXGLUE_ENABLE_PERF_COUNTERS
class ScopedAfsReadTimer {
 public:
  ScopedAfsReadTimer() : started_(rex::chrono::Clock::QueryHostTickCount()) {}
  ~ScopedAfsReadTimer() {
    const uint64_t frequency = rex::chrono::Clock::QueryHostTickFrequency();
    const uint64_t ended = rex::chrono::Clock::QueryHostTickCount();
    if (frequency && ended >= started_) {
      PROFILE_AFS_READ_TIME_US(
          static_cast<int64_t>((ended - started_) * 1000000 / frequency));
    }
  }

 private:
  uint64_t started_;
};
#endif

// Whether a manifest entry stays inside the archive directory. Purely lexical:
// resolving all 34000 entries on disk took 12 seconds at every launch on Windows
// and more than a minute on Proton.
bool IsContainedRelativePath(const std::filesystem::path& path) {
  if (path.empty() || path.has_root_path()) return false;
  for (const auto& component : path) {
    if (component == "..") return false;
  }
  return true;
}

bool ParseU64(std::string_view value, uint64_t* output) {
  try {
    size_t used = 0;
    const auto parsed = std::stoull(std::string(value), &used, 10);
    if (used != value.size()) return false;
    *output = parsed;
    return true;
  } catch (...) {
    return false;
  }
}

std::string CanonicalGuestPath(std::string_view path) {
  std::string normalized;
  normalized.reserve(path.size());
  bool leading_separator = true;
  for (unsigned char character : path) {
    if (character == '/' || character == '\\') {
      if (!leading_separator) normalized.push_back('\\');
      leading_separator = true;
      continue;
    }
    normalized.push_back(static_cast<char>(std::tolower(character)));
    leading_separator = false;
  }
  while (!normalized.empty() && normalized.back() == '\\') normalized.pop_back();
  return normalized;
}

class DirectoryAfsFile final : public rex::filesystem::File {
 public:
  DirectoryAfsFile(uint32_t file_access, rex::filesystem::Entry* entry)
      : File(file_access, entry) {}

  void Destroy() override { delete this; }
  X_STATUS ReadSync(std::span<uint8_t> buffer, size_t byte_offset,
                    size_t* out_bytes_read) override;
  X_STATUS WriteSync(std::span<const uint8_t>, size_t, size_t*) override {
    return X_STATUS_ACCESS_DENIED;
  }
  X_STATUS SetLength(size_t) override { return X_STATUS_ACCESS_DENIED; }

 private:
  bool logged_first_read_ = false;
};

class DirectoryAfsEntry final : public rex::filesystem::Entry {
 public:
  DirectoryAfsEntry(rex::filesystem::Device* device, rex::filesystem::Entry* parent,
                    std::string_view guest_path,
                     VirtualAfs archive)
      : Entry(device, parent, guest_path), archive_(std::move(archive)) {
    attributes_ = rex::filesystem::kFileAttributeNormal;
    size_ = static_cast<size_t>(archive_.size());
    allocation_size_ = size_;
  }

  X_STATUS Open(uint32_t desired_access, rex::filesystem::File** out_file) override {
    if (!(desired_access & (rex::filesystem::FileAccess::kGenericRead |
                            rex::filesystem::FileAccess::kFileReadData))) {
      return X_STATUS_ACCESS_DENIED;
    }
    REXLOG_DEBUG("Opening directory-backed AFS '{}' ({} bytes)", absolute_path(), size());
    *out_file = new DirectoryAfsFile(desired_access, this);
    return X_STATUS_SUCCESS;
  }

  const VirtualAfs& archive() const { return archive_; }

 private:
  VirtualAfs archive_;
};

X_STATUS DirectoryAfsFile::ReadSync(std::span<uint8_t> buffer, size_t byte_offset,
                                    size_t* out_bytes_read) {
  if (!(file_access_ & (rex::filesystem::FileAccess::kGenericRead |
                        rex::filesystem::FileAccess::kFileReadData))) {
    return X_STATUS_ACCESS_DENIED;
  }
  auto* entry = static_cast<DirectoryAfsEntry*>(entry_);
  if (byte_offset >= entry->archive().size()) {
    *out_bytes_read = 0;
    return X_STATUS_END_OF_FILE;
  }
  const auto readable = static_cast<size_t>(
      std::min<uint64_t>(buffer.size(), entry->archive().size() - byte_offset));
  if (!logged_first_read_) {
    REXLOG_DEBUG("First directory-backed AFS read: '{}' offset={} requested={} readable={}",
                entry->absolute_path(), byte_offset, buffer.size(), readable);
    logged_first_read_ = true;
  }
  if (!entry->archive().Read(byte_offset, buffer.data(), readable)) {
    *out_bytes_read = 0;
    return X_STATUS_UNSUCCESSFUL;
  }
  *out_bytes_read = readable;
  return readable == buffer.size() ? X_STATUS_SUCCESS : X_STATUS_END_OF_FILE;
}

class DirectoryAfsDevice final : public rex::filesystem::HostPathDevice {
 public:
  DirectoryAfsDevice(std::string_view mount_path, const std::filesystem::path& host_path)
      : HostPathDevice(mount_path, host_path, true) {}

  bool Initialize() override {
    if (!HostPathDevice::Initialize()) return false;
    auto* archive_directory = HostPathDevice::ResolvePath("data\\X360");
    if (!archive_directory) return false;
    constexpr std::array<std::pair<std::string_view, std::string_view>, 4> kPacks = {{
        {"data\\x360\\st_pack_boot_pt_x360.afs", "boot"},
        {"data\\x360\\st_pack_game_pt_x360.afs", "game"},
        {"data\\x360\\st_pack_progress_pt_x360.afs", "progress"},
        {"data\\x360\\st_pack_sound_pt_x360.afs", "sound"},
    }};
    for (const auto& [guest_path, directory] : kPacks) {
      auto archive = VirtualAfs::Open(host_path() / "data" / "X360" / directory);
      if (!archive.valid()) return false;
      auto entry = std::make_unique<DirectoryAfsEntry>(this, archive_directory, guest_path,
                                                       std::move(archive));
      if (!archive_directory->AdoptChild(std::move(entry))) return false;
    }
    return true;
  }
};

}  // namespace

VirtualAfs VirtualAfs::Open(const std::filesystem::path& directory) {
  VirtualAfs archive;
  archive.directory_ = directory;

  std::ifstream manifest(directory / kManifestName.data());
  std::ifstream header(directory / kHeaderName.data(), std::ios::binary);
  std::ifstream footer(directory / kFooterName.data(), std::ios::binary);
  if (!manifest || !header || !footer) return archive;

  archive.header_ = std::vector<uint8_t>(std::istreambuf_iterator<char>(header), {});
  archive.footer_ = std::vector<uint8_t>(std::istreambuf_iterator<char>(footer), {});
  if (archive.header_.size() < 8 || std::memcmp(archive.header_.data(), "AFS\0", 4) != 0) {
    return archive;
  }

  std::string line;
  while (std::getline(manifest, line)) {
    if (line.empty()) continue;
    if (line.starts_with("# archive_size=")) {
      if (!ParseU64(std::string_view(line).substr(15), &archive.archive_size_)) return archive;
      continue;
    }
    if (line.starts_with("# footer_offset=")) {
      if (!ParseU64(std::string_view(line).substr(16), &archive.footer_offset_)) return archive;
      continue;
    }
    if (line.front() == '#') continue;
    const auto first_tab = line.find('\t');
    const auto second_tab = line.find('\t', first_tab + 1);
    if (first_tab == std::string::npos || second_tab == std::string::npos) return archive;

    VirtualAfsEntry entry;
    if (!ParseU64(std::string_view(line).substr(0, first_tab), &entry.offset) ||
        !ParseU64(std::string_view(line).substr(first_tab + 1, second_tab - first_tab - 1),
                  &entry.size)) {
      return archive;
    }
    entry.relative_path = std::filesystem::path(line.substr(second_tab + 1));
    if (!IsContainedRelativePath(entry.relative_path)) {
      return archive;
    }
    entry.texts = MayNameXboxLive(entry.relative_path.filename().string());
    if (entry.offset > std::numeric_limits<uint64_t>::max() - entry.size) return archive;
    if (archive.archive_size_ && entry.offset + entry.size > archive.archive_size_) return archive;
    archive.archive_size_ = std::max(archive.archive_size_, entry.offset + entry.size);
    archive.entries_.push_back(std::move(entry));
  }

  if (archive.entries_.empty()) return archive;

  std::sort(archive.entries_.begin(), archive.entries_.end(),
            [](const VirtualAfsEntry& left, const VirtualAfsEntry& right) {
              return left.offset < right.offset;
            });
  for (size_t index = 1; index < archive.entries_.size(); ++index) {
    const auto& previous = archive.entries_[index - 1];
    if (previous.offset + previous.size > archive.entries_[index].offset) return archive;
  }
  const auto payload_end = archive.entries_.back().offset + archive.entries_.back().size;
  if (archive.footer_offset_ < payload_end || archive.footer_offset_ < archive.header_.size() ||
      archive.footer_offset_ > archive.archive_size_ ||
      archive.footer_.size() != archive.archive_size_ - archive.footer_offset_) {
    return archive;
  }
  archive.archive_size_ = std::max<uint64_t>(archive.archive_size_, archive.header_.size());
  archive.changes_ = std::make_shared<VirtualAfsChanges>();
  archive.valid_ = !archive.entries_.empty();
  return archive;
}

bool VirtualAfs::Read(uint64_t offset, void* destination, size_t length) const {
  if (!valid_ || offset > archive_size_ || length > archive_size_ - offset) return false;
#ifdef REXGLUE_ENABLE_PERF_COUNTERS
  ScopedAfsReadTimer timer;
#endif
  PROFILE_AFS_READ_CALL();
  auto* output = static_cast<uint8_t*>(destination);
  std::memset(output, 0, length);

  // Header spans from byte zero to the first 0x800-aligned payload offset.
  if (offset < header_.size()) {
    const auto readable = std::min<uint64_t>(length, header_.size() - offset);
    std::memcpy(output, header_.data() + offset, static_cast<size_t>(readable));
  }

  if (offset < archive_size_ && offset + length > footer_offset_) {
    const auto read_start = std::max(offset, footer_offset_);
    const auto read_end = std::min<uint64_t>(offset + length, archive_size_);
    std::memcpy(output + (read_start - offset), footer_.data() + (read_start - footer_offset_),
                static_cast<size_t>(read_end - read_start));
  }

  const uint64_t requested_end = offset + length;
  // Entries are validated as non-overlapping and sorted by offset in Open().
  // Most reads touch a single extracted file, so starting at the first entry
  // whose end can overlap the requested range avoids walking an entire AFS
  // manifest on every ReadFile call during streaming and loading.
  const auto first_overlapping = std::lower_bound(
      entries_.begin(), entries_.end(), offset,
      [](const VirtualAfsEntry& entry, uint64_t requested_start) {
        return entry.offset + entry.size <= requested_start;
      });
  for (auto entry_it = first_overlapping;
       entry_it != entries_.end() && entry_it->offset < requested_end; ++entry_it) {
    const auto& entry = *entry_it;
    const uint64_t entry_end = entry.offset + entry.size;
    const uint64_t read_start = std::max(offset, entry.offset);
    const uint64_t read_end = std::min(requested_end, entry_end);
    if (read_start >= read_end) continue;

    if (entry.texts) {
      // "Xbox LIVE" in the texts replaced with the service for online play, on the first read.
      std::lock_guard lock(changes_->mutex);
      auto changed = changes_->files.find(entry.offset);
      if (changed == changes_->files.end()) {
        std::ifstream source(directory_ / entry.relative_path, std::ios::binary);
        std::vector<uint8_t> file(std::istreambuf_iterator<char>(source), {});
        std::vector<uint8_t> replaced;
        if (file.size() == entry.size) {
          replaced = ReplaceXboxLive(file);
        }
        if (!replaced.empty()) {
          REXLOG_INFO("Texts of {}: Xbox LIVE replaced with Steam", entry.relative_path.string());
        }
        changed = changes_->files.emplace(entry.offset, std::move(replaced)).first;
      }
      if (changed->second.size() == entry.size) {
        std::memcpy(output + (read_start - offset),
                    changed->second.data() + (read_start - entry.offset),
                    static_cast<size_t>(read_end - read_start));
        continue;
      }
    }

    PROFILE_AFS_SOURCE_OPEN();
    std::ifstream source(directory_ / entry.relative_path, std::ios::binary);
    if (!source) return false;
    source.seekg(static_cast<std::streamoff>(read_start - entry.offset));
    source.read(reinterpret_cast<char*>(output + (read_start - offset)),
                static_cast<std::streamsize>(read_end - read_start));
    if (source.gcount() != static_cast<std::streamsize>(read_end - read_start)) return false;
  }
  PROFILE_AFS_READ_BYTES(static_cast<int64_t>(length));
  return true;
}

VirtualAfsValidation VirtualAfs::ValidateAssetTree(const std::filesystem::path& game_root) {
  constexpr std::string_view kPacks[] = {"boot", "game", "progress", "sound"};
  for (const auto pack : kPacks) {
    const auto path = game_root / "data" / "X360" / std::string(pack);
    const auto archive = Open(path);
    if (!archive.valid()) {
      return {false, "missing or invalid directory archive: " + path.string()};
    }
  }
  return {true, {}};
}

bool InstallDirectoryAfsOverlay(rex::Runtime& runtime, const std::filesystem::path& game_root) {
  constexpr std::string_view kGameMount = "\\Device\\Harddisk0\\Partition1";
  constexpr std::string_view kDiskMount = "\\Device\\Harddisk0";
  auto* file_system = runtime.file_system();
  if (!file_system || !file_system->UnregisterDevice(kGameMount)) return false;

  // Reinsert the Partition1 device before the raw-disk null device: ReXGlue
  // resolves devices in registration order, not by longest matching prefix.
  file_system->UnregisterDevice(kDiskMount);
  auto overlay = std::make_unique<DirectoryAfsDevice>(kGameMount, game_root);
  if (!overlay->Initialize() || !file_system->RegisterDevice(std::move(overlay))) return false;

  auto null_device = std::make_unique<rex::filesystem::NullDevice>(
      std::string(kDiskMount), std::initializer_list<std::string>{"\\Partition0", "\\Cache0", "\\Cache1"});
  if (null_device->Initialize()) file_system->RegisterDevice(std::move(null_device));
  return true;
}

}  // namespace rb1
