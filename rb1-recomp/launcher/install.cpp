// The ISO is read directly (XDVDFS, the file system of Xbox discs), so nothing else is needed on
// any system. Only what the port uses is written: default.xex, the movies and the four AFS packs
// as directories (files named by the AFL indexes next to the launcher, with the header, footer
// and manifest that VirtualAfs of the game reads), as tools/extract_afs.py does.
#include "install.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "platform.h"

namespace launcher {

namespace {

constexpr uint64_t kSector = 2048;
// Where the game partition starts: an xiso, and the full disc images of XGD2, XGD3 and XGD1.
constexpr uint64_t kPartitions[] = {0, 0xFD90000, 0x2080000, 0x18300000};
constexpr char kMagic[] = "MICROSOFT*XBOX*MEDIA";
// default.xex of Dragon Ball: Raging Blast (Europe), the one the port is made from.
constexpr uint64_t kXexSize = 7512064;
constexpr uint32_t kXexCrc = 0x84BDC39B;
constexpr uint64_t kChunk = 4 * 1024 * 1024;

struct Pack {
  const char* name;
  const char* archive;
  const char* index;
};
constexpr Pack kPacks[] = {
    {"boot", "data/x360/st_pack_boot_pt_x360.afs", "st_pack_boot_pt_x360.afl"},
    {"game", "data/x360/st_pack_game_pt_x360.afs", "st_pack_game_pt_x360.afl"},
    {"progress", "data/x360/st_pack_progress_pt_x360.afs", "st_pack_progress_pt_x360.afl"},
    {"sound", "data/x360/st_pack_sound_pt_x360.afs", "st_pack_sound_pt_X360.afl"},
};

std::string Lower(std::string_view text) {
  std::string result(text);
  for (char& c : result) {
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  }
  return result;
}

uint16_t Get16(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }
uint32_t Get32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

uint32_t Crc32(const uint8_t* data, size_t size, uint32_t crc = 0) {
  static const std::array<uint32_t, 256> table = [] {
    std::array<uint32_t, 256> t{};
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      t[i] = c;
    }
    return t;
  }();
  crc = ~crc;
  for (size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
  return ~crc;
}

struct Entry {
  std::string path;   // As on the disc, with '/'.
  std::string lower;  // For finding it.
  uint64_t offset = 0;
  uint64_t size = 0;
  bool directory = false;
};

class Iso {
 public:
  bool Open(const fs::path& path, std::string& error) {
    file_.open(path, std::ios::binary);
    if (!file_) {
      error = L("No se puede abrir el archivo.", "The file can't be opened.");
      return false;
    }
    file_.seekg(0, std::ios::end);
    file_size_ = uint64_t(file_.tellg());
    for (uint64_t partition : kPartitions) {
      uint8_t volume[32] = {};
      if (partition + 32 * kSector + sizeof(volume) > file_size_ ||
          !Read(partition + 32 * kSector, volume, sizeof(volume)) ||
          std::memcmp(volume, kMagic, 20) != 0) {
        continue;
      }
      partition_ = partition;
      if (!ReadTable(Get32(volume + 20), Get32(volume + 24), "", 0)) {
        error = L("El sistema de archivos de la imagen está dañado.", "The file system of the image is damaged.");
        return false;
      }
      return true;
    }
    error = L("No es una imagen de disco de Xbox 360.", "It isn't an Xbox 360 disc image.");
    return false;
  }

  bool Read(uint64_t offset, void* data, size_t size) {
    file_.clear();
    file_.seekg(std::streamoff(offset));
    file_.read(static_cast<char*>(data), std::streamsize(size));
    return file_.gcount() == std::streamsize(size);
  }

  const Entry* Find(std::string_view path) const {
    const std::string key = Lower(path);
    for (const Entry& entry : entries_) {
      if (entry.lower == key) return &entry;
    }
    return nullptr;
  }

  std::vector<const Entry*> Files(std::string_view folder) const {
    const std::string prefix = Lower(folder) + "/";
    std::vector<const Entry*> files;
    for (const Entry& entry : entries_) {
      if (!entry.directory && entry.lower.size() > prefix.size() &&
          entry.lower.compare(0, prefix.size(), prefix) == 0 &&
          entry.lower.find('/', prefix.size()) == std::string::npos) {
        files.push_back(&entry);
      }
    }
    return files;
  }

  uint64_t Absolute(uint64_t sector) const { return partition_ + sector * kSector; }

 private:
  bool ReadTable(uint32_t sector, uint32_t size, const std::string& prefix, int depth) {
    if (depth > 32 || entries_.size() > 200000) return false;
    if (size == 0) return true;
    if (Absolute(sector) + size > file_size_ || size > 64 * 1024 * 1024) return false;
    std::vector<uint8_t> table(size);
    if (!Read(Absolute(sector), table.data(), size)) return false;
    std::set<uint32_t> visited;
    return Walk(table, 0, prefix, depth, visited);
  }

  // The entries of a directory are a binary tree; their offsets count 4-byte units.
  bool Walk(const std::vector<uint8_t>& table, uint32_t offset, const std::string& prefix,
            int depth, std::set<uint32_t>& visited) {
    if (offset + 14 > table.size() || !visited.insert(offset).second) return true;
    const uint8_t* node = table.data() + offset;
    const uint16_t left = Get16(node);
    const uint16_t right = Get16(node + 2);
    if (left == 0xFFFF && right == 0xFFFF) return true;  // Padding: an empty directory.
    const uint32_t sector = Get32(node + 4);
    const uint32_t size = Get32(node + 8);
    const uint8_t attributes = node[12];
    const uint8_t name_length = node[13];
    if (offset + 14 + name_length > table.size()) return false;
    if (left && left != 0xFFFF && !Walk(table, uint32_t(left) * 4, prefix, depth, visited)) {
      return false;
    }
    Entry entry;
    entry.path = prefix + std::string(reinterpret_cast<const char*>(node + 14), name_length);
    entry.lower = Lower(entry.path);
    entry.offset = Absolute(sector);
    entry.size = size;
    entry.directory = (attributes & 0x10) != 0;
    entries_.push_back(entry);
    if (entry.directory && !ReadTable(sector, size, entry.path + "/", depth + 1)) return false;
    if (right && right != 0xFFFF && !Walk(table, uint32_t(right) * 4, prefix, depth, visited)) {
      return false;
    }
    return true;
  }

  std::ifstream file_;
  uint64_t file_size_ = 0;
  uint64_t partition_ = 0;
  std::vector<Entry> entries_;
};

class Progress {
 public:
  Progress(Task& task, uint64_t total) : task_(task), total_(std::max<uint64_t>(total, 1)) {}
  void Add(uint64_t bytes) {
    done_ += bytes;
    task_.fraction = float(double(std::min(done_, total_)) / double(total_));
  }

 private:
  Task& task_;
  uint64_t total_;
  uint64_t done_ = 0;
};

bool WriteBytes(const fs::path& path, const void* data, size_t size) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out.write(static_cast<const char*>(data), std::streamsize(size));
  return bool(out);
}

// Copies a range of the ISO to a file.
bool CopyRange(Iso& iso, uint64_t offset, uint64_t size, const fs::path& path, Progress& progress,
               std::vector<uint8_t>& buffer) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return false;
  while (size) {
    const size_t block = size_t(std::min<uint64_t>(size, kChunk));
    if (!iso.Read(offset, buffer.data(), block)) return false;
    out.write(reinterpret_cast<const char*>(buffer.data()), std::streamsize(block));
    if (!out) return false;
    offset += block;
    size -= block;
    progress.Add(block);
  }
  return true;
}

// The name of an entry inside the directory, as safe_name of extract_afs.py.
std::string SafeName(const std::string& name, size_t index) {
  char unnamed[32];
  std::snprintf(unnamed, sizeof(unnamed), "__unnamed_%05zu.bin", index);
  std::string normalized = name;
  std::replace(normalized.begin(), normalized.end(), '\\', '/');
  if (normalized.empty() || normalized[0] == '/') return unnamed;
  std::string result;
  size_t start = 0;
  while (start <= normalized.size()) {
    size_t end = normalized.find('/', start);
    if (end == std::string::npos) end = normalized.size();
    const std::string part = normalized.substr(start, end - start);
    if (part == "..") return unnamed;
    if (!part.empty() && part != ".") {
      if (!result.empty()) result += '/';
      result += part;
    }
    start = end + 1;
  }
  return result.empty() ? std::string(unnamed) : result;
}

// "name__00012.ext" for a repeated name (Path.stem and Path.suffix of Python).
std::string Renamed(const std::string& relative, size_t index) {
  const size_t slash = relative.rfind('/');
  const std::string folder = slash == std::string::npos ? "" : relative.substr(0, slash + 1);
  const std::string file = slash == std::string::npos ? relative : relative.substr(slash + 1);
  const size_t dot = file.rfind('.');
  const bool has_suffix = dot != std::string::npos && dot > 0 && dot + 1 < file.size();
  std::string stem = has_suffix ? file.substr(0, dot) : file;
  const std::string suffix = has_suffix ? file.substr(dot) : "";
  char number[16];
  std::snprintf(number, sizeof(number), "%05zu", index);
  if (stem.empty()) stem = std::string("entry_") + number;
  return folder + stem + "__" + number + suffix;
}

bool ExtractPack(Iso& iso, const Entry& archive, const fs::path& index_path, const fs::path& output,
                 Progress& progress, std::vector<uint8_t>& buffer, std::string& error) {
  uint8_t header[8];
  if (archive.size < 8 || !iso.Read(archive.offset, header, 8) || std::memcmp(header, "AFS", 4)) {
    error = archive.path + L(" no es un paquete AFS.", " isn't an AFS pack.");
    return false;
  }
  const uint32_t count = Get32(header + 4);
  if (count == 0 || count > 1000000 || 8 + uint64_t(count) * 8 > archive.size) {
    error = archive.path + L(" tiene una tabla no válida.", " has an invalid table.");
    return false;
  }
  std::vector<uint8_t> table(size_t(count) * 8);
  if (!iso.Read(archive.offset + 8, table.data(), table.size())) {
    error = L("No se puede leer ", "Can't read ") + archive.path + ".";
    return false;
  }

  std::ifstream index_file(index_path, std::ios::binary);
  std::vector<uint8_t> index((std::istreambuf_iterator<char>(index_file)),
                             std::istreambuf_iterator<char>());
  static const uint8_t kAflMagic[12] = {'A', 'F', 'L', 0, 1, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF};
  if (index.size() < 16 || std::memcmp(index.data(), kAflMagic, 12) ||
      Get32(index.data() + 12) != count || index.size() < 16 + size_t(count) * 32) {
    error = L("Falta o no coincide el índice ", "Missing or wrong index ") + ToUtf8(index_path.filename()) +
            L(" (debe estar en la carpeta afl, junto al instalador).", " (it must be in the afl folder, next to the installer).");
    return false;
  }

  uint64_t header_size = UINT64_MAX;
  uint64_t footer_offset = 0;
  for (uint32_t i = 0; i < count; ++i) {
    const uint64_t offset = Get32(table.data() + i * 8);
    const uint64_t size = Get32(table.data() + i * 8 + 4);
    if (offset % 0x800 || offset + size > archive.size) {
      error = archive.path + L(" tiene una entrada no válida.", " has an invalid entry.");
      return false;
    }
    header_size = std::min(header_size, offset);
    footer_offset = std::max(footer_offset, offset + size);
  }

  fs::create_directories(output);
  std::vector<uint8_t> blob(static_cast<size_t>(header_size));
  if (!iso.Read(archive.offset, blob.data(), blob.size()) ||
      !WriteBytes(output / ".afs-header.bin", blob.data(), blob.size())) {
    error = L("No se puede escribir en la carpeta del juego.", "Can't write to the folder of the game.");
    return false;
  }
  progress.Add(header_size);

  std::string manifest = "# rb1-directory-afs-v1\n# archive_size=" + std::to_string(archive.size) +
                         "\n# footer_offset=" + std::to_string(footer_offset) + "\n";
  std::unordered_set<std::string> seen;
  for (uint32_t i = 0; i < count; ++i) {
    const uint64_t offset = Get32(table.data() + i * 8);
    const uint64_t size = Get32(table.data() + i * 8 + 4);
    const char* raw = reinterpret_cast<const char*>(index.data() + 16 + size_t(i) * 32);
    const std::string name(raw, strnlen(raw, 32));
    std::string relative = SafeName(name, i);
    if (!seen.insert(Lower(relative)).second) {
      relative = Renamed(relative, i);
      seen.insert(Lower(relative));
    }
    const fs::path destination = output / FromUtf8(relative);
    fs::create_directories(destination.parent_path());
    if (!CopyRange(iso, archive.offset + offset, size, destination, progress, buffer)) {
      error = L("No se puede copiar ", "Can't copy ") + relative + L(" (¿disco lleno?).", " (disk full?).");
      return false;
    }
    manifest += std::to_string(offset) + "\t" + std::to_string(size) + "\t" + relative + "\n";
  }

  blob.resize(size_t(archive.size - footer_offset));
  if (!iso.Read(archive.offset + footer_offset, blob.data(), blob.size()) ||
      !WriteBytes(output / ".afs-footer.bin", blob.data(), blob.size()) ||
      !WriteBytes(output / ".afs-manifest.tsv", manifest.data(), manifest.size())) {
    error = L("No se puede escribir en la carpeta del juego.", "Can't write to the folder of the game.");
    return false;
  }
  progress.Add(archive.size - footer_offset);
  return true;
}

}  // namespace

bool GameInstalled(const fs::path& game_dir) {
  std::error_code error;
  const fs::path assets = game_dir / "assets";
  if (fs::file_size(assets / "default.xex", error) != kXexSize || error) return false;
  for (const Pack& pack : kPacks) {
    if (!fs::is_regular_file(assets / "data" / "X360" / pack.name / ".afs-manifest.tsv", error)) {
      return false;
    }
  }
  return true;
}

void InstallFromIso(const fs::path& iso_path, const fs::path& game_dir, Task& task) {
  std::string error;
  task.SetStage(L("Leyendo la imagen...", "Reading the image..."));
  Iso iso;
  if (!iso.Open(iso_path, error)) return task.Fail(error);

  const Entry* xex = iso.Find("default.xex");
  std::vector<uint8_t> xex_data;
  if (xex && xex->size == kXexSize) {
    xex_data.resize(size_t(xex->size));
    if (!iso.Read(xex->offset, xex_data.data(), xex_data.size())) xex_data.clear();
  }
  if (xex_data.empty() || Crc32(xex_data.data(), xex_data.size()) != kXexCrc) {
    return task.Fail(
        L("Esta imagen no es Dragon Ball: Raging Blast (Europa) de Xbox 360, la versión del port.",
          "This image isn't Dragon Ball: Raging Blast (Europe) for Xbox 360, the version of the port."));
  }

  std::vector<const Entry*> archives;
  uint64_t total = xex->size;
  for (const Pack& pack : kPacks) {
    const Entry* archive = iso.Find(pack.archive);
    if (!archive) return task.Fail(L("Falta ", "Missing ") + pack.archive + L(" en la imagen.", " in the image."));
    archives.push_back(archive);
    total += archive->size;
  }
  const std::vector<const Entry*> movies = iso.Files("data/x360/movie");
  for (const Entry* movie : movies) total += movie->size;

  std::error_code fs_error;
  const fs::space_info space = fs::space(game_dir, fs_error);
  if (!fs_error && space.available < total + 256ull * 1024 * 1024) {
    return task.Fail(L("No hay espacio suficiente: hacen falta unos ", "Not enough space: about ") +
                     std::to_string((total >> 20) / 1024 + 1) + L(" GB libres.", " GB free are needed."));
  }

  // Into a new folder, which replaces the old one only when everything is ready.
  const fs::path staging = game_dir / "assets.new";
  fs::remove_all(staging, fs_error);
  const fs::path x360 = staging / "data" / "X360";
  fs::create_directories(x360 / "movie", fs_error);
  if (fs_error) return task.Fail(L("No se puede crear la carpeta del juego: ", "Can't create the folder of the game: ") + fs_error.message());

  Progress progress(task, total);
  std::vector<uint8_t> buffer(kChunk);
  if (!WriteBytes(staging / "default.xex", xex_data.data(), xex_data.size())) {
    return task.Fail(L("No se puede escribir en la carpeta del juego.", "Can't write to the folder of the game."));
  }
  progress.Add(xex->size);

  task.SetStage(L("Copiando los vídeos...", "Copying the movies..."));
  for (const Entry* movie : movies) {
    const std::string name = movie->path.substr(movie->path.rfind('/') + 1);
    if (!CopyRange(iso, movie->offset, movie->size, x360 / "movie" / FromUtf8(name), progress,
                   buffer)) {
      return task.Fail(L("No se puede copiar ", "Can't copy ") + name + L(" (¿disco lleno?).", " (disk full?)."));
    }
  }

  const fs::path indexes = ExeDir() / "afl";
  for (size_t i = 0; i < std::size(kPacks); ++i) {
    task.SetStage(L("Desempaquetando ", "Unpacking ") + kPacks[i].name + "...");
    if (!ExtractPack(iso, *archives[i], indexes / kPacks[i].index, x360 / kPacks[i].name, progress,
                     buffer, error)) {
      return task.Fail(error);
    }
  }

  task.SetStage(L("Terminando...", "Finishing..."));
  const fs::path assets = game_dir / "assets";
  const fs::path old = game_dir / "assets.old";
  fs::remove_all(old, fs_error);
  if (fs::exists(assets, fs_error)) {
    fs::rename(assets, old, fs_error);
    if (fs_error) return task.Fail(L("No se puede reemplazar la carpeta assets (¿está el juego abierto?).",
                                   "Can't replace the assets folder (is the game open?)."));
  }
  fs::rename(staging, assets, fs_error);
  if (fs_error) return task.Fail(L("No se puede crear la carpeta assets: ", "Can't create the assets folder: ") + fs_error.message());
  fs::remove_all(old, fs_error);
  task.fraction = 1.0f;
  task.SetStage(L("Listo.", "Done."));
  task.finished = true;
}

}  // namespace launcher
