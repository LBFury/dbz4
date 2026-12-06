#include "button_icons.h"

#include "generated/rb1_init.h"

#include <rex/cvar.h>
#include <rex/graphics/guest_texture_hook.h>
#include <rex/logging.h>
#include <rex/memory.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <cmath>
#include <map>
#include <optional>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

REXCVAR_DECLARE(uint32_t, user_language);
REXCVAR_DEFINE_BOOL(buttons_option, true, "Input", "Show the Buttons setting in Options > Controls");

namespace rb1 {
namespace {

enum class Style : int { kX360, kPS3, kSteamOS, kCount };
constexpr size_t kStyleCount = size_t(Style::kCount);
constexpr std::array<const char*, kStyleCount> kStyleNames = {"X360", "PS3", "SteamOS"};
constexpr std::array<const char*, kStyleCount> kStyleFolders = {"x360", "ps3", "steamos"};

// Packs with textures that are specific to the controller. The icons inside of the texts are in the
// root of the folder of a style, the rest are in folders named like their packs.
struct Pack {
  const char* folder;
  const char* spr_file;
  const char* spr_name;
  const char* vram_file;
  const char* vram_name;
  // Of the localized packs with textures replaced in every style.
  const char* language = nullptr;
};
constexpr const char* kTitlesPack = "14_titledummy_localize";
// The labels of the main menu, "Xbox LIVE" replaced with "Online Battle" from the PS3 version, in
// <executable>/textures/menu_text_plate/menu_text_03_<language>.dds.
constexpr const char* kTextPlatePack = "menu_text_plate";
constexpr const char* kXboxLiveLabel = "menu_text_03_xbox";
// The items of the online menu, "Xbox LIVE Party" (off: not selected, on: selected) replaced with
// <executable>/textures/text_common_menu/<name>_<language>.dds, or <name>.dds for every language.
constexpr const char* kOnlineMenuPack = "text_common_menu";
constexpr const char* kXboxLiveItems[] = {"tx_online_off004", "tx_online_on004"};

constexpr Pack kPacks[] = {
    {"", "boot/system_x360.pak", "dbz_font_pad_X360.spr", "boot/dbz_font_pad_X360.vram",
     "dbz_font_pad_X360.vram"},
    {"option_hard", "progress/option_common.spr", "option_hard.spr", "progress/option_common.vram",
     "option_hard.vram"},
    {"instruction_controller", "game/battle_x360.pak", "instruction_controller.spr",
     "game/effect_resident_v.pak", "instruction_controller.vram"},
    {"mapselect_hard", "progress/mapselect.mez", "mapselect_hard.spr", "progress/mapselect.vram",
     "mapselect_hard.vram"},
    {"07customize_namepldummy_Hard", "progress/07collection.mez",
     "07customize_namepldummy_Hard.spr", "progress/07collection.vram",
     "07customize_namepldummy_Hard.vram"},
    {"07itemlistdummy_Hard", "progress/07collection.mez", "07itemlistdummy_Hard.spr",
     "progress/07collection.vram", "07itemlistdummy_Hard.vram"},
    {"07skillchangedummy_Hard", "progress/07collection.mez", "07skillchangedummy_Hard.spr",
     "progress/07collection.vram", "07skillchangedummy_Hard.vram"},
    {"07skilllistdummy_Hard", "progress/07collection.mez", "07skilllistdummy_Hard.spr",
     "progress/07collection.vram", "07skilllistdummy_Hard.vram"},
    {"ico_lr_animedummy_Hard", "progress/07collection.mez", "ico_lr_animedummy_Hard.spr",
     "progress/07collection.vram", "ico_lr_animedummy_Hard.vram"},
    {"pl_skill_animedummy_Hard", "progress/07collection.mez", "pl_skill_animedummy_Hard.spr",
     "progress/07collection.vram", "pl_skill_animedummy_Hard.vram"},
    {"04_ob_rank_filtrdummy_Hard", "progress/04_ob_rank_anime.mez",
     "04_ob_rank_filtrdummy_Hard.spr", "progress/04_ob_rank_anime.vram",
     "04_ob_rank_filtrdummy_Hard.vram"},
    {"04_ob_rank_ctgrdummy_Hard", "progress/04_ob_rank_anime.mez", "04_ob_rank_ctgrdummy_Hard.spr",
     "progress/04_ob_rank_anime.vram", "04_ob_rank_ctgrdummy_Hard.vram"},
    {"08_msm_lr_animedummy_Hard", "progress/08_msm_his.mez", "08_msm_lr_animedummy_Hard.spr",
     "progress/08_msm_his.vram", "08_msm_lr_animedummy_Hard.vram"},
    {"08_msm_bgm_buttondummy_Hard", "progress/08_msm_bgm_anime2.mez",
     "08_msm_bgm_buttondummy_Hard.spr", "progress/08_msm_bgm_anime2.vram",
     "08_msm_bgm_buttondummy_Hard.vram"},
    // Titles of the screens, in every language (the order of the archive).
    {kTitlesPack, "progress/14_titledummy_localize.spr", "14_titledummy_localize.spr",
     "progress/14_titledummy_localize.vram", "14_titledummy_localize.vram", "DE"},
    {kTitlesPack, "progress/14_titledummy_localize__00448.spr", "14_titledummy_localize.spr",
     "progress/14_titledummy_localize__00449.vram", "14_titledummy_localize.vram", "FR"},
    {kTitlesPack, "progress/14_titledummy_localize__00511.spr", "14_titledummy_localize.spr",
     "progress/14_titledummy_localize__00512.vram", "14_titledummy_localize.vram", "IT"},
    {kTitlesPack, "progress/14_titledummy_localize__00577.spr", "14_titledummy_localize.spr",
     "progress/14_titledummy_localize__00578.vram", "14_titledummy_localize.vram", "JP"},
    {kTitlesPack, "progress/14_titledummy_localize__00579.spr", "14_titledummy_localize.spr",
     "progress/14_titledummy_localize__00580.vram", "14_titledummy_localize.vram", "UK"},
    {kTitlesPack, "progress/14_titledummy_localize__00643.spr", "14_titledummy_localize.spr",
     "progress/14_titledummy_localize__00644.vram", "14_titledummy_localize.vram", "SP"},
    {kTitlesPack, "progress/14_titledummy_localize__00706.spr", "14_titledummy_localize.spr",
     "progress/14_titledummy_localize__00707.vram", "14_titledummy_localize.vram", "US"},
    {kTextPlatePack, "progress/menu_text_plate.spr", "menu_text_plate.spr",
     "progress/menu_text_plate.vram", "menu_text_plate.vram", "DE"},
    {kTextPlatePack, "progress/menu_text_plate__00418.spr", "menu_text_plate.spr",
     "progress/menu_text_plate__00419.vram", "menu_text_plate.vram", "FR"},
    {kTextPlatePack, "progress/menu_text_plate__00481.spr", "menu_text_plate.spr",
     "progress/menu_text_plate__00482.vram", "menu_text_plate.vram", "IT"},
    {kTextPlatePack, "progress/menu_text_plate__00548.spr", "menu_text_plate.spr",
     "progress/menu_text_plate__00549.vram", "menu_text_plate.vram", "JP"},
    {kTextPlatePack, "progress/menu_text_plate__00614.spr", "menu_text_plate.spr",
     "progress/menu_text_plate__00615.vram", "menu_text_plate.vram", "SP"},
    {kTextPlatePack, "progress/menu_text_plate__00676.spr", "menu_text_plate.spr",
     "progress/menu_text_plate__00677.vram", "menu_text_plate.vram", "UK"},
    {kTextPlatePack, "progress/menu_text_plate__00739.spr", "menu_text_plate.spr",
     "progress/menu_text_plate__00740.vram", "menu_text_plate.vram", "US"},
    {kOnlineMenuPack, "progress/text_common_menu_JP.spr", "text_common_menu_JP.spr",
     "progress/text_common_menu_JP.vram", "text_common_menu_JP.vram", "DE"},
    {kOnlineMenuPack, "progress/text_common_menu_JP__00422.spr", "text_common_menu_JP.spr",
     "progress/text_common_menu_JP__00423.vram", "text_common_menu_JP.vram", "FR"},
    {kOnlineMenuPack, "progress/text_common_menu_JP__00485.spr", "text_common_menu_JP.spr",
     "progress/text_common_menu_JP__00486.vram", "text_common_menu_JP.vram", "IT"},
    {kOnlineMenuPack, "progress/text_common_menu_JP__00552.spr", "text_common_menu_JP.spr",
     "progress/text_common_menu_JP__00553.vram", "text_common_menu_JP.vram", "JP"},
    {kOnlineMenuPack, "progress/text_common_menu_JP__00618.spr", "text_common_menu_JP.spr",
     "progress/text_common_menu_JP__00619.vram", "text_common_menu_JP.vram", "SP"},
    {kOnlineMenuPack, "progress/text_common_menu_JP__00680.spr", "text_common_menu_JP.spr",
     "progress/text_common_menu_JP__00681.vram", "text_common_menu_JP.vram", "UK"},
    {kOnlineMenuPack, "progress/text_common_menu_JP__00744.spr", "text_common_menu_JP.spr",
     "progress/text_common_menu_JP__00745.vram", "text_common_menu_JP.vram", "US"},
};
// The title "Xbox LIVE" of the main menu is replaced with "Online Battle" of the same language, which
// the game has for the online menus, like on the PS3.
constexpr const char* kXboxLiveTitle = "tx_title_021";
constexpr const char* kOnlineBattleTitle = "tx_title_004";

// Buttons of the Options > Controls screen that are displayed with the icons of the texts unless
// they're replaced separately.
constexpr std::pair<const char*, const char*> kDefaultIcons[] = {
    {"ico_maru", "02"}, {"ico_sikaku", "03"}, {"ico_sankaku", "04"}, {"ico_bats", "05"},
    {"ico_l1", "06"},   {"ico_l2", "07"},     {"ico_r1", "09"},      {"ico_r2", "10"}};

uint32_t Be32(const uint8_t* data) {
  return uint32_t(data[0]) << 24 | uint32_t(data[1]) << 16 | uint32_t(data[2]) << 8 | data[3];
}
uint32_t Le32(const uint8_t* data) {
  return uint32_t(data[3]) << 24 | uint32_t(data[2]) << 16 | uint32_t(data[1]) << 8 | data[0];
}

std::vector<uint8_t> ReadFile(const std::filesystem::path& path) {
  std::ifstream stream(path, std::ios::binary);
  return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>());
}

// The compressed containers of the game: STPZ > 0DCS > blocks of LZ, with an STPK inside.
std::vector<uint8_t> Decompress(const std::vector<uint8_t>& file) {
  std::vector<uint8_t> out;
  if (file.size() < 32 || std::memcmp(file.data(), "STPZ", 4)) {
    return file;
  }
  if (std::memcmp(file.data() + 16, "0DCS", 4)) {
    return out;
  }
  const size_t total = Le32(file.data() + 20);
  out.reserve(total);
  size_t position = 32;
  while (out.size() < total && position + 16 <= file.size()) {
    const size_t size = Le32(file.data() + position + 8);
    if (std::memcmp(file.data() + position, "0LCS", 4) || size < 16 ||
        position + size > file.size()) {
      break;
    }
    const uint8_t* source = file.data() + position + 16;
    const uint8_t* end = file.data() + position + size;
    while (source < end) {
      const uint8_t value = *source++;
      size_t length = value >> 1;
      if (value & 1) {
        if (source == end || *source > out.size() || !*source) {
          return {};
        }
        for (size_t from = out.size() - *source++; length; --length) {
          out.push_back(out[from++]);
        }
      } else {
        length = std::min(length, size_t(end - source));
        out.insert(out.end(), source, source + length);
        source += length;
      }
    }
    position += size;
  }
  return out;
}

std::string_view FindEntry(std::string_view pack, std::string_view name, int depth = 0) {
  if (pack.size() < 16 || pack.substr(0, 4) != "STPK" || depth > 5) {
    return {};
  }
  const auto* data = reinterpret_cast<const uint8_t*>(pack.data());
  const uint32_t count = Be32(data + 8);
  // The names are cut to 31 characters.
  const std::string_view cut = name.substr(0, 31);
  for (uint32_t i = 0; i < count && 64 + size_t(i) * 48 <= pack.size(); ++i) {
    const uint32_t offset = Be32(data + 16 + i * 48);
    const uint32_t size = Be32(data + 20 + i * 48);
    if (offset > pack.size() || size > pack.size() - offset) {
      continue;
    }
    const char* entry_name = pack.data() + 32 + i * 48;
    const std::string_view entry(pack.data() + offset, size);
    if (entry.substr(0, 4) == "STPK") {
      const std::string_view inner = FindEntry(entry, name, depth + 1);
      if (!inner.empty()) {
        return inner;
      }
    } else if (std::string_view(entry_name, strnlen(entry_name, 32)).substr(0, 31) == cut) {
      return entry;
    }
  }
  return {};
}

constexpr uint32_t kBlockSize = 16;  // DXT5.
constexpr uint32_t kDxt5Log2 = 4;
constexpr uint32_t k8888Log2 = 2;

// Offset of an element (a block or a pixel) of a tiled texture.
uint32_t TiledOffset(uint32_t x, uint32_t y, uint32_t pitch, uint32_t log2 = kDxt5Log2) {
  const uint32_t macro = ((x >> 5) + (y >> 5) * (pitch >> 5)) << (log2 + 7);
  const uint32_t micro = ((x & 7) + ((y & 0xE) << 2)) << log2;
  const uint32_t offset = macro + ((micro & ~0xFu) << 1) + (micro & 0xF) + ((y & 1) << 4);
  return ((offset & ~0x1FFu) << 3) + ((y & 16) << 7) + ((offset & 0x1C0) << 2) +
         (((((y & 8) >> 2) + (x >> 3)) & 3) << 6) + (offset & 0x3F);
}

// Of DXT5 blocks, or of pixels with 8 bits per component.
struct Layout {
  uint32_t blocks_x = 0;
  uint32_t blocks_y = 0;
  bool tiled = false;
  uint32_t element_log2 = kDxt5Log2;

  bool dxt5() const { return element_log2 == kDxt5Log2; }
  uint32_t element_size() const { return 1u << element_log2; }
  uint32_t width() const { return dxt5() ? blocks_x * 4 : blocks_x; }
  uint32_t height() const { return dxt5() ? blocks_y * 4 : blocks_y; }
  uint32_t pitch() const { return (blocks_x + 31) & ~31u; }
  // In the data as stored here (rows of linear textures without padding).
  uint32_t ElementOffset(uint32_t x, uint32_t y) const {
    return tiled ? TiledOffset(x, y, pitch(), element_log2) : (y * blocks_x + x) << element_log2;
  }
  // The memory taken by the texture as pieces of the same size: the rows of a linear one without
  // the padding between them, and the entire memory of a tiled one.
  uint32_t piece_count() const { return tiled ? 1 : blocks_y; }
  uint32_t piece_size() const {
    return tiled ? pitch() * ((blocks_y + 31) & ~31u) * element_size() : blocks_x * element_size();
  }
  uint32_t piece_stride() const { return pitch() * element_size(); }
  uint32_t size() const { return piece_count() * piece_size(); }
  bool operator<(const Layout& other) const {
    return std::tie(blocks_x, blocks_y, tiled, element_log2) <
           std::tie(other.blocks_x, other.blocks_y, other.tiled, other.element_log2);
  }
};

uint64_t Hash(uint64_t hash, const uint8_t* data, size_t size) {
  for (size_t i = 0; i < size; ++i) {
    hash = (hash ^ data[i]) * 0x100000001B3ull;
  }
  return hash;
}
constexpr uint64_t kHashSeed = 0xCBF29CE484222325ull;

struct Texture {
  std::string pack;
  std::string name;
  Layout layout;
  // In the format of the guest, empty if a style doesn't have it.
  std::array<std::vector<uint8_t>, kStyleCount> data;
  // If not empty, used with every style.
  std::vector<uint8_t> replacement;

  const std::vector<uint8_t>& DataFor(Style style) const {
    if (!replacement.empty()) {
      return replacement;
    }
    const std::vector<uint8_t>& own = data[size_t(style)];
    return own.empty() ? data[size_t(Style::kX360)] : own;
  }
};

// 8 bits per component, RGBA.
struct Image {
  uint32_t width = 0;
  uint32_t height = 0;
  std::vector<uint8_t> rgba;
};

void Expand565(uint16_t color, uint8_t* out) {
  out[0] = uint8_t(((color >> 11) & 31) * 255 / 31);
  out[1] = uint8_t(((color >> 5) & 63) * 255 / 63);
  out[2] = uint8_t((color & 31) * 255 / 31);
}

void Dxt5AlphaLevels(uint8_t a0, uint8_t a1, uint8_t* levels) {
  levels[0] = a0;
  levels[1] = a1;
  if (a0 > a1) {
    for (int i = 1; i < 7; ++i) {
      levels[1 + i] = uint8_t(((7 - i) * a0 + i * a1) / 7);
    }
  } else {
    for (int i = 1; i < 5; ++i) {
      levels[1 + i] = uint8_t(((5 - i) * a0 + i * a1) / 5);
    }
    levels[6] = 0;
    levels[7] = 255;
  }
}

// Block in the byte order of DDS files.
void DecodeDxt5(const uint8_t* block, uint8_t (*pixels)[4]) {
  uint8_t alpha[8];
  Dxt5AlphaLevels(block[0], block[1], alpha);
  uint64_t alpha_bits = 0;
  for (int i = 0; i < 6; ++i) {
    alpha_bits |= uint64_t(block[2 + i]) << (8 * i);
  }
  uint8_t colors[4][3];
  Expand565(uint16_t(block[8] | block[9] << 8), colors[0]);
  Expand565(uint16_t(block[10] | block[11] << 8), colors[1]);
  for (int c = 0; c < 3; ++c) {
    colors[2][c] = uint8_t((2 * colors[0][c] + colors[1][c]) / 3);
    colors[3][c] = uint8_t((colors[0][c] + 2 * colors[1][c]) / 3);
  }
  const uint32_t indices = Le32(block + 12);
  for (int i = 0; i < 16; ++i) {
    const uint8_t* color = colors[(indices >> (2 * i)) & 3];
    pixels[i][0] = color[0];
    pixels[i][1] = color[1];
    pixels[i][2] = color[2];
    pixels[i][3] = alpha[(alpha_bits >> (3 * i)) & 7];
  }
}

void EncodeDxt5(const uint8_t (*pixels)[4], uint8_t* block) {
  uint8_t alpha_min = 255, alpha_max = 0;
  int low[3] = {255, 255, 255}, high[3] = {0, 0, 0};
  bool any_visible = false;
  for (int i = 0; i < 16; ++i) {
    alpha_min = std::min(alpha_min, pixels[i][3]);
    alpha_max = std::max(alpha_max, pixels[i][3]);
    any_visible |= pixels[i][3] != 0;
  }
  for (int i = 0; i < 16; ++i) {
    if (any_visible && !pixels[i][3]) {
      continue;
    }
    for (int c = 0; c < 3; ++c) {
      low[c] = std::min(low[c], int(pixels[i][c]));
      high[c] = std::max(high[c], int(pixels[i][c]));
    }
  }
  block[0] = alpha_max;
  block[1] = alpha_min;
  uint8_t alpha[8];
  Dxt5AlphaLevels(alpha_max, alpha_min, alpha);
  uint64_t alpha_bits = 0;
  for (int i = 0; i < 16; ++i) {
    int best = 0;
    for (int k = 1; k < 8; ++k) {
      if (std::abs(int(alpha[k]) - pixels[i][3]) < std::abs(int(alpha[best]) - pixels[i][3])) {
        best = k;
      }
    }
    alpha_bits |= uint64_t(best) << (3 * i);
  }
  for (int i = 0; i < 6; ++i) {
    block[2 + i] = uint8_t(alpha_bits >> (8 * i));
  }
  auto to565 = [](const int* color) {
    return uint16_t((std::min(31, (color[0] * 31 + 127) / 255) << 11) |
                    (std::min(63, (color[1] * 63 + 127) / 255) << 5) |
                    std::min(31, (color[2] * 31 + 127) / 255));
  };
  uint16_t c0 = to565(high), c1 = to565(low);
  if (c0 < c1) {
    std::swap(c0, c1);
  }
  block[8] = uint8_t(c0);
  block[9] = uint8_t(c0 >> 8);
  block[10] = uint8_t(c1);
  block[11] = uint8_t(c1 >> 8);
  uint8_t colors[4][3];
  Expand565(c0, colors[0]);
  Expand565(c1, colors[1]);
  for (int c = 0; c < 3; ++c) {
    colors[2][c] = uint8_t((2 * colors[0][c] + colors[1][c]) / 3);
    colors[3][c] = uint8_t((colors[0][c] + 2 * colors[1][c]) / 3);
  }
  uint32_t indices = 0;
  for (int i = 0; i < 16; ++i) {
    int best = 0, best_distance = INT32_MAX;
    for (int k = 0; k < (c0 == c1 ? 1 : 4); ++k) {
      int distance = 0;
      for (int c = 0; c < 3; ++c) {
        const int d = int(colors[k][c]) - pixels[i][c];
        distance += d * d;
      }
      if (distance < best_distance) {
        best = k;
        best_distance = distance;
      }
    }
    indices |= uint32_t(best) << (2 * i);
  }
  block[12] = uint8_t(indices);
  block[13] = uint8_t(indices >> 8);
  block[14] = uint8_t(indices >> 16);
  block[15] = uint8_t(indices >> 24);
}

// From the format of the guest: DXT5 with 16-bit words swapped, or ARGB.
Image DecodeGuest(const std::vector<uint8_t>& data, const Layout& layout) {
  Image image;
  image.width = layout.width();
  image.height = layout.height();
  image.rgba.assign(size_t(image.width) * image.height * 4, 0);
  for (uint32_t y = 0; y < layout.blocks_y; ++y) {
    for (uint32_t x = 0; x < layout.blocks_x; ++x) {
      const uint8_t* element = data.data() + layout.ElementOffset(x, y);
      if (!layout.dxt5()) {
        uint8_t* pixel = image.rgba.data() + (size_t(y) * image.width + x) * 4;
        pixel[0] = element[1];
        pixel[1] = element[2];
        pixel[2] = element[3];
        pixel[3] = element[0];
        continue;
      }
      uint8_t block[kBlockSize];
      for (uint32_t k = 0; k < kBlockSize; k += 2) {
        block[k] = element[k + 1];
        block[k + 1] = element[k];
      }
      uint8_t pixels[16][4];
      DecodeDxt5(block, pixels);
      for (int i = 0; i < 16; ++i) {
        std::memcpy(image.rgba.data() + ((size_t(y) * 4 + i / 4) * image.width + x * 4 + i % 4) * 4,
                    pixels[i], 4);
      }
    }
  }
  return image;
}

// Into a copy of the original data, so what's between the rows stays the same.
std::vector<uint8_t> EncodeGuest(const Image& image, const Layout& layout,
                                 std::vector<uint8_t> data) {
  for (uint32_t y = 0; y < layout.blocks_y; ++y) {
    for (uint32_t x = 0; x < layout.blocks_x; ++x) {
      uint8_t* element = data.data() + layout.ElementOffset(x, y);
      if (!layout.dxt5()) {
        const uint8_t* pixel = image.rgba.data() + (size_t(y) * image.width + x) * 4;
        element[0] = pixel[3];
        element[1] = pixel[0];
        element[2] = pixel[1];
        element[3] = pixel[2];
        continue;
      }
      uint8_t pixels[16][4];
      for (int i = 0; i < 16; ++i) {
        std::memcpy(pixels[i],
                    image.rgba.data() + ((size_t(y) * 4 + i / 4) * image.width + x * 4 + i % 4) * 4,
                    4);
      }
      uint8_t block[kBlockSize];
      EncodeDxt5(pixels, block);
      for (uint32_t k = 0; k < kBlockSize; k += 2) {
        element[k] = block[k + 1];
        element[k + 1] = block[k];
      }
    }
  }
  return data;
}

// A rectangle of an image.
struct Box {
  uint32_t left = 0;
  uint32_t top = 0;
  uint32_t width = 0;
  uint32_t height = 0;
};

// The rectangle of the visible pixels of an image, or the whole image if none is.
Box VisibleBox(const Image& image) {
  uint32_t left = image.width, top = image.height, right = 0, bottom = 0;
  for (uint32_t y = 0; y < image.height; ++y) {
    for (uint32_t x = 0; x < image.width; ++x) {
      if (image.rgba[(size_t(y) * image.width + x) * 4 + 3] > 24) {
        left = std::min(left, x);
        top = std::min(top, y);
        right = std::max(right, x + 1);
        bottom = std::max(bottom, y + 1);
      }
    }
  }
  if (left >= right || top >= bottom) {
    return Box{0, 0, image.width, image.height};
  }
  return Box{left, top, right - left, bottom - top};
}

// The visible part of an image, with a pixel more around it for the soft edges.
Image CropVisible(const Image& image) {
  const Box visible = VisibleBox(image);
  const uint32_t left = visible.left ? visible.left - 1 : 0;
  const uint32_t top = visible.top ? visible.top - 1 : 0;
  const uint32_t right = std::min(image.width, visible.left + visible.width + 1);
  const uint32_t bottom = std::min(image.height, visible.top + visible.height + 1);
  Image crop;
  crop.width = right - left;
  crop.height = bottom - top;
  crop.rgba.resize(size_t(crop.width) * crop.height * 4);
  for (uint32_t y = 0; y < crop.height; ++y) {
    std::memcpy(crop.rgba.data() + size_t(y) * crop.width * 4,
                image.rgba.data() + (size_t(top + y) * image.width + left) * 4, size_t(crop.width) * 4);
  }
  return crop;
}

// The icon scaled to fit into a box of an empty image, in its middle, bilinearly with premultiplied
// alpha, dimmed for the buttons that are pressed.
Image Compose(const Image& icon, uint32_t width, uint32_t height, const Box& box, bool dim) {
  Image image;
  image.width = width;
  image.height = height;
  image.rgba.assign(size_t(width) * height * 4, 0);
  const float scale =
      std::min(float(box.width) / float(icon.width), float(box.height) / float(icon.height));
  const uint32_t scaled_width = std::min(width, uint32_t(std::lround(icon.width * scale)));
  const uint32_t scaled_height = std::min(height, uint32_t(std::lround(icon.height * scale)));
  const uint32_t left =
      std::min(width - scaled_width, box.left + (box.width - std::min(box.width, scaled_width)) / 2);
  const uint32_t top = std::min(height - scaled_height,
                                box.top + (box.height - std::min(box.height, scaled_height)) / 2);
  auto texel = [&icon](int x, int y, float* out) {
    x = std::clamp(x, 0, int(icon.width) - 1);
    y = std::clamp(y, 0, int(icon.height) - 1);
    const uint8_t* p = icon.rgba.data() + (size_t(y) * icon.width + x) * 4;
    const float a = p[3] / 255.0f;
    out[0] = p[0] * a;
    out[1] = p[1] * a;
    out[2] = p[2] * a;
    out[3] = p[3];
  };
  for (uint32_t y = 0; y < scaled_height; ++y) {
    for (uint32_t x = 0; x < scaled_width; ++x) {
      const float u = (x + 0.5f) / scale - 0.5f, v = (y + 0.5f) / scale - 0.5f;
      const int x0 = int(std::floor(u)), y0 = int(std::floor(v));
      const float fx = u - x0, fy = v - y0;
      float a[4], b[4], c[4], d[4], sum[4];
      texel(x0, y0, a);
      texel(x0 + 1, y0, b);
      texel(x0, y0 + 1, c);
      texel(x0 + 1, y0 + 1, d);
      for (int k = 0; k < 4; ++k) {
        sum[k] = (a[k] * (1 - fx) + b[k] * fx) * (1 - fy) + (c[k] * (1 - fx) + d[k] * fx) * fy;
      }
      uint8_t* out = image.rgba.data() + (size_t(top + y) * width + left + x) * 4;
      const float alpha = sum[3];
      for (int k = 0; k < 3; ++k) {
        const float value = alpha > 0.0f ? sum[k] * 255.0f / alpha : 0.0f;
        out[k] = uint8_t(std::clamp(value * (dim ? 0.6f : 1.0f), 0.0f, 255.0f));
      }
      out[3] = uint8_t(std::clamp(alpha * (dim ? 0.85f : 1.0f), 0.0f, 255.0f));
    }
  }
  return image;
}

// Textures of packs that are made from the icons of the texts when a style doesn't have them.
struct Generated {
  const char* number;
  // 0 - the whole texture.
  uint32_t box;
  bool dim;
  // In the place of the visible part of the original, rather than the whole texture.
  bool fit = false;
};

std::optional<Generated> GetGenerated(const std::string& pack, const std::string& name) {
  if (pack == "instruction_controller") {
    // Quick time events.
    static const std::pair<const char*, const char*> kBoost[] = {
        {"ico_boost_sankaku", "04"}, {"ico_boost_batsu", "05"},    {"ico_boost_maru", "02"},
        {"ico_boost_sikaku", "03"},  {"ico_boost_l1", "06"},       {"ico_boost_l2", "07"},
        {"ico_boost_r1", "09"},      {"ico_boost_r2", "10"},       {"ico_boost_stick_up", "12"},
        {"ico_boost_stick_d", "13"}, {"ico_boost_stick_r", "14"},  {"ico_boost_stick_l", "15"}};
    for (const auto& [texture, number] : kBoost) {
      if (name == texture) {
        return Generated{number, 48, false};
      }
    }
    if (name.rfind("ico_boost_stick_0", 0) == 0) {
      return Generated{"08", 48, false};
    }
    return std::nullopt;
  }
  // Shoulder buttons in the museum, the map selection and the rankings, light when not pressed and
  // dark when pressed. They take the place of the visible part of the originals.
  std::string_view button = name;
  for (std::string_view prefix : {"ico_", "tx_btn_", "tx_"}) {
    if (button.substr(0, prefix.size()) == prefix) {
      button.remove_prefix(prefix.size());
      break;
    }
  }
  static const std::pair<const char*, const char*> kShoulders[] = {
      {"l1", "06"}, {"l2", "07"}, {"r1", "09"}, {"r2", "10"}};
  for (const auto& [shoulder, number] : kShoulders) {
    if (button == std::string(shoulder) + "_on" || button == std::string(shoulder) + "_off") {
      return Generated{number, 0, button.substr(button.size() - 3) == "_on", true};
    }
  }
  static const std::pair<const char*, const char*> kRightStick[] = {
      {"r3_000", "16"}, {"r3_001", "18"}, {"r3_002", "17"}, {"r3_003", "19"}, {"r3_004", "25"}};
  for (const auto& [stick, number] : kRightStick) {
    if (button == stick) {
      return Generated{number, 0, false};
    }
  }
  return std::nullopt;
}

// Of the localized packs.
std::string_view GameLanguage() {
  switch (REXCVAR_GET(user_language)) {
    case 2:
      return "JP";
    case 3:
      return "DE";
    case 4:
      return "FR";
    case 5:
      return "SP";
    case 6:
      return "IT";
    default:
      return "US";
  }
}

class ButtonIcons {
 public:
  void Initialize(rex::Runtime& runtime, const std::filesystem::path& game_root,
                  const std::filesystem::path& executable_dir,
                  const std::filesystem::path& user_data_dir) {
    base_ = runtime.memory()->virtual_membase();
    settings_path_ = user_data_dir / "buttons.cfg";
    std::string saved;
    if (std::ifstream(settings_path_) >> saved) {
      for (size_t i = 0; i < kStyleCount; ++i) {
        if (saved == kStyleFolders[i]) {
          style_ = int(i);
        }
      }
    }
    LoadTextures(game_root / "data" / "X360", executable_dir / "buttons");
    // UTF-16LE with a byte order mark, like the texts of the game.
    strings_ = runtime.memory()->SystemHeapAlloc(256);
    rex::graphics::SetGuestTextureLoadHook(
        [](const rex::graphics::GuestTextureLoad& load) { Instance().OnTextureLoad(load); });
  }

  static ButtonIcons& Instance() {
    // Never destroyed, may still be used by other threads when the process is exiting.
    static ButtonIcons* icons = new ButtonIcons();
    return *icons;
  }

  bool initialized() const { return strings_ != 0; }

  void ChangeStyle(int direction) {
    const int count = int(Style::kCount);
    const Style style = Style((style_.load() + direction + count) % count);
    style_ = int(style);
    std::map<uint32_t, size_t> used;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      used = used_;
    }
    // The lock must not be held, the writes go through the write watches of the GPU emulation, as
    // if they were done by the guest.
    for (const auto& [address, index] : used) {
      const auto known = known_.find(HashGuest(address, textures_[index].layout));
      if (known != known_.end() && known->second == index) {
        Write(address, textures_[index], style);
      } else {
        // The memory is used for something else now.
        std::lock_guard<std::mutex> lock(mutex_);
        used_.erase(address);
      }
    }
    std::ofstream(settings_path_) << kStyleFolders[size_t(style)] << "\n";
  }

  // Guest addresses of the strings for the menu.
  uint32_t label_string() const { return strings_; }
  uint32_t value_string() const { return strings_ + 128; }

  void UpdateStrings() {
    WriteString(label_string(), Label());
    std::u16string value = u"< ";
    for (const char* c = kStyleNames[size_t(style_.load())]; *c; ++c) {
      value.push_back(char16_t(*c));
    }
    value += u" >";
    WriteString(value_string(), value);
  }

 private:
  static std::u16string Label() {
    switch (REXCVAR_GET(user_language)) {
      case 2:
        return u"ボタン";
      case 3:
        return u"Tasten";
      case 4:
        return u"Boutons";
      case 5:
        return u"Botones";
      case 6:
        return u"Pulsanti";
      case 9:
        return u"Botões";
      default:
        return u"Buttons";
    }
  }

  void WriteString(uint32_t address, const std::u16string& text) {
    uint8_t* destination = base_ + address;
    const size_t length = std::min(text.size(), size_t(60));
    destination[0] = 0xFF;
    destination[1] = 0xFE;
    for (size_t i = 0; i <= length; ++i) {
      const char16_t c = i < length ? text[i] : u'\0';
      destination[2 + i * 2] = uint8_t(c);
      destination[3 + i * 2] = uint8_t(c >> 8);
    }
  }

  void LoadTextures(const std::filesystem::path& data_root, const std::filesystem::path& styles) {
    std::map<std::string, std::vector<uint8_t>> files;
    const auto file = [&files, &data_root](const char* path) {
      auto it = files.find(path);
      if (it == files.end()) {
        it = files.emplace(path, Decompress(ReadFile(data_root / path))).first;
      }
      return std::string_view(reinterpret_cast<const char*>(it->second.data()), it->second.size());
    };
    for (const Pack& pack : kPacks) {
      const bool root = !pack.folder[0];
      // The localized textures may be the same in every language (like "Xbox LIVE"), and need to be
      // replaced with what's in the language of the game.
      if (pack.language && GameLanguage() != pack.language) {
        continue;
      }
      const size_t first = textures_.size();
      LoadOriginals(pack, FindEntry(file(pack.spr_file), pack.spr_name),
                    FindEntry(file(pack.vram_file), pack.vram_name));
      if (textures_.size() == first && root) {
        REXLOG_WARN("Button icons: the original textures weren't found");
        return;
      }
      if (pack.folder == kTextPlatePack) {
        for (size_t i = first; i < textures_.size(); ++i) {
          Texture& texture = textures_[i];
          if (texture.name != kXboxLiveLabel) {
            continue;
          }
          const std::filesystem::path path = styles.parent_path() / "textures" / kTextPlatePack /
                                             (std::string("menu_text_03_") + pack.language + ".dds");
          Image image;
          if (LoadDds(ReadFile(path), texture.layout.width(), texture.layout.height(), image)) {
            texture.replacement =
                EncodeGuest(image, texture.layout, texture.data[size_t(Style::kX360)]);
          }
        }
        continue;
      }
      if (pack.folder == kOnlineMenuPack) {
        // Only the items naming Xbox LIVE are kept, and only if there's something to replace them.
        std::vector<Texture> kept;
        for (size_t i = first; i < textures_.size(); ++i) {
          Texture& texture = textures_[i];
          if (std::find(std::begin(kXboxLiveItems), std::end(kXboxLiveItems), texture.name) ==
              std::end(kXboxLiveItems)) {
            continue;
          }
          const std::filesystem::path folder = styles.parent_path() / "textures" / kOnlineMenuPack;
          Image image;
          const uint32_t width = texture.layout.width(), height = texture.layout.height();
          if (LoadDds(ReadFile(folder / (texture.name + "_" + pack.language + ".dds")), width, height,
                      image) ||
              LoadDds(ReadFile(folder / (texture.name + ".dds")), width, height, image)) {
            texture.replacement =
                EncodeGuest(image, texture.layout, texture.data[size_t(Style::kX360)]);
            kept.push_back(std::move(texture));
          }
        }
        textures_.erase(textures_.begin() + first, textures_.end());
        std::move(kept.begin(), kept.end(), std::back_inserter(textures_));
        continue;
      }
      if (pack.folder == kTitlesPack) {
        const auto find = [this, first](const char* name) -> Texture* {
          for (size_t i = first; i < textures_.size(); ++i) {
            if (textures_[i].name == name) {
              return &textures_[i];
            }
          }
          return nullptr;
        };
        Texture* live = find(kXboxLiveTitle);
        const Texture* online = find(kOnlineBattleTitle);
        if (live && online && !(live->layout < online->layout) && !(online->layout < live->layout)) {
          live->replacement = online->data[size_t(Style::kX360)];
        }
        continue;
      }
      for (size_t style = 0; style < kStyleCount; ++style) {
        LoadReplacements(styles / kStyleFolders[style] / pack.folder, Style(style), root, first);
      }
    }
    // Icons of the Options screen are the same as those inside of the texts unless overridden.
    for (Texture& texture : textures_) {
      if (texture.pack != "option_hard") {
        continue;
      }
      for (const auto& [name, number] : kDefaultIcons) {
        if (texture.name != name) {
          continue;
        }
        for (const Texture& icon : textures_) {
          if (icon.pack.empty() && icon.name.substr(0, 2) == number) {
            for (size_t style = 0; style < kStyleCount; ++style) {
              if (texture.data[style].empty()) {
                texture.data[style] = icon.data[style];
              }
            }
          }
        }
      }
    }
    GenerateFromIcons();
    for (size_t i = 0; i < textures_.size(); ++i) {
      layouts_.insert(textures_[i].layout);
      for (const std::vector<uint8_t>& data : textures_[i].data) {
        if (!data.empty()) {
          known_.emplace(Hash(kHashSeed, data.data(), data.size()), i);
        }
      }
      if (!textures_[i].replacement.empty()) {
        const std::vector<uint8_t>& data = textures_[i].replacement;
        known_.emplace(Hash(kHashSeed, data.data(), data.size()), i);
      }
    }
    REXLOG_INFO("Button icons: {} textures in {} packs, {} style", textures_.size(),
                std::size(kPacks), kStyleNames[size_t(style_.load())]);
  }

  void GenerateFromIcons() {
    std::map<std::string, size_t> icons;
    for (size_t i = 0; i < textures_.size(); ++i) {
      if (textures_[i].pack.empty()) {
        icons.emplace(textures_[i].name.substr(0, 2), i);
      }
    }
    uint32_t generated = 0;
    for (Texture& texture : textures_) {
      if (texture.pack.empty() || texture.pack == "option_hard") {
        continue;
      }
      const std::optional<Generated> rule = GetGenerated(texture.pack, texture.name);
      if (!rule) {
        continue;
      }
      const auto icon = icons.find(rule->number);
      if (icon == icons.end()) {
        continue;
      }
      const Texture& source = textures_[icon->second];
      for (Style style : {Style::kPS3, Style::kSteamOS}) {
        if (!texture.data[size_t(style)].empty() || source.data[size_t(style)].empty()) {
          continue;
        }
        Image image = DecodeGuest(source.data[size_t(style)], source.layout);
        const uint32_t width = texture.layout.width(), height = texture.layout.height();
        Box box;
        if (rule->box) {
          // Wide icons (with arrows) as they are, square ones a bit larger, in the middle.
          box.width = image.width > image.height ? width : rule->box;
          box.height = image.width > image.height ? height : rule->box;
          box.left = (width - std::min(width, box.width)) / 2;
          box.top = (height - std::min(height, box.height)) / 2;
        } else if (rule->fit) {
          // The visible part of the icon where the original button is drawn, about as large (the
          // shapes differ, like the tall triggers of the Xbox 360), and at most a quarter larger on
          // each side.
          image = CropVisible(image);
          const Box visible =
              VisibleBox(DecodeGuest(texture.data[size_t(Style::kX360)], texture.layout));
          const float scale = std::min(
              {std::sqrt(float(visible.width) * float(visible.height) /
                         (float(image.width) * float(image.height))),
               1.25f * float(visible.width) / float(image.width),
               1.25f * float(visible.height) / float(image.height),
               float(width) / float(image.width), float(height) / float(image.height)});
          box.width = std::clamp(uint32_t(std::lround(image.width * scale)), 1u, width);
          box.height = std::clamp(uint32_t(std::lround(image.height * scale)), 1u, height);
          const long center_x = long(visible.left) + long(visible.width) / 2;
          const long center_y = long(visible.top) + long(visible.height) / 2;
          box.left = uint32_t(std::clamp(center_x - long(box.width) / 2, 0L, long(width - box.width)));
          box.top =
              uint32_t(std::clamp(center_y - long(box.height) / 2, 0L, long(height - box.height)));
        } else {
          box.width = width;
          box.height = height;
        }
        texture.data[size_t(style)] = EncodeGuest(Compose(image, width, height, box, rule->dim),
                                                  texture.layout, texture.data[size_t(Style::kX360)]);
        ++generated;
      }
    }
    if (generated) {
      REXLOG_INFO("Button icons: {} textures made from the icons of the texts", generated);
    }
  }

  void LoadOriginals(const Pack& pack, std::string_view spr, std::string_view vram) {
    // SPR3, or the older SPR with the table of textures earlier.
    if (spr.size() < 96 || spr.substr(0, 3) != "SPR") {
      return;
    }
    const auto* data = reinterpret_cast<const uint8_t*>(spr.data());
    size_t entries = spr.find("TX2D", 80);
    if (entries == std::string_view::npos) {
      return;
    }
    size_t end = entries;
    while (end + 32 <= spr.size() && spr.substr(end, 4) == "TX2D") {
      end += 32;
    }
    for (size_t entry = entries; entry < end; entry += 32) {
      const size_t info = end + Be32(data + entry + 12);
      const size_t name_offset = 80 + std::max<size_t>(Be32(data + entry + 8), 1);
      if (info + 36 > spr.size() || name_offset >= spr.size()) {
        continue;
      }
      const uint32_t flags = Be32(data + info);
      const uint32_t offset = Be32(data + info + 4);
      const uint32_t width = Be32(data + info + 16) >> 16;
      const uint32_t height = Be32(data + info + 16) & 0xFFFF;
      const uint32_t mips = Be32(data + info + 20) & 0xFFFF;
      const uint32_t format = Be32(data + info + 32);
      // DXT5, or 32 bits per pixel.
      const bool dxt5 = format == 0x18000000;
      if ((!dxt5 && (format || Be32(data + info + 12) != width * height * 4)) || mips != 1 ||
          !width || !height) {
        continue;
      }
      Texture texture;
      texture.pack = pack.folder;
      texture.name = std::string(spr.data() + name_offset,
                                 strnlen(spr.data() + name_offset, spr.size() - name_offset));
      texture.name = texture.name.substr(0, texture.name.rfind('.'));
      texture.layout.element_log2 = dxt5 ? kDxt5Log2 : k8888Log2;
      texture.layout.blocks_x = dxt5 ? (width + 3) / 4 : width;
      texture.layout.blocks_y = dxt5 ? (height + 3) / 4 : height;
      texture.layout.tiled = !(flags & 0x80);
      std::vector<uint8_t>& original = texture.data[size_t(Style::kX360)];
      bool valid = true;
      for (uint32_t i = 0; i < texture.layout.piece_count(); ++i) {
        const size_t piece = size_t(offset) + size_t(i) * texture.layout.piece_stride();
        if (piece + texture.layout.piece_size() > vram.size()) {
          valid = false;
          break;
        }
        const auto* source = reinterpret_cast<const uint8_t*>(vram.data()) + piece;
        original.insert(original.end(), source, source + texture.layout.piece_size());
      }
      if (valid) {
        textures_.push_back(std::move(texture));
      }
    }
  }

  void LoadReplacements(const std::filesystem::path& folder, Style style, bool by_number,
                        size_t first) {
    std::error_code error;
    uint32_t loaded = 0;
    for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
      if (entry.path().extension() != ".dds" && entry.path().extension() != ".DDS") {
        continue;
      }
      const std::string name = entry.path().stem().string();
      for (size_t i = first; i < textures_.size(); ++i) {
        Texture& texture = textures_[i];
        if (by_number ? texture.name.substr(0, 2) != name.substr(0, 2) || name.size() < 2 ||
                            name[0] < '0' || name[0] > '9'
                      : texture.name != name) {
          continue;
        }
        std::vector<uint8_t> file = ReadFile(entry.path());
        const Layout& layout = texture.layout;
        if (!layout.dxt5()) {
          Image image;
          if (!LoadDds(file, layout.width(), layout.height(), image)) {
            REXLOG_WARN("Button icons: {} must be a DDS of {}x{}, DXT5 or 32-bit", name,
                        layout.width(), layout.height());
            continue;
          }
          texture.data[size_t(style)] =
              EncodeGuest(image, layout, texture.data[size_t(Style::kX360)]);
          ++loaded;
          continue;
        }
        if (file.size() < 128 + size_t(layout.blocks_x) * layout.blocks_y * kBlockSize ||
            std::memcmp(file.data(), "DDS ", 4) || std::memcmp(file.data() + 84, "DXT5", 4) ||
            (Le32(file.data() + 12) + 3) / 4 != layout.blocks_y ||
            (Le32(file.data() + 16) + 3) / 4 != layout.blocks_x) {
          REXLOG_WARN("Button icons: {} must be a DXT5 DDS of {}x{}", name, layout.blocks_x * 4,
                      layout.blocks_y * 4);
          continue;
        }
        std::vector<uint8_t> data = texture.data[size_t(Style::kX360)];
        for (uint32_t y = 0; y < layout.blocks_y; ++y) {
          for (uint32_t x = 0; x < layout.blocks_x; ++x) {
            const uint8_t* source = file.data() + 128 + (y * layout.blocks_x + x) * kBlockSize;
            uint8_t* destination = data.data() + layout.ElementOffset(x, y);
            for (uint32_t k = 0; k < kBlockSize; k += 2) {
              destination[k] = source[k + 1];
              destination[k + 1] = source[k];
            }
          }
        }
        texture.data[size_t(style)] = std::move(data);
        ++loaded;
      }
    }
    if (loaded) {
      REXLOG_INFO("Button icons: {} replaced from {}", loaded, folder.string());
    }
  }

  static bool LoadDds(const std::vector<uint8_t>& file, uint32_t width, uint32_t height,
                      Image& image) {
    if (file.size() < 128 || std::memcmp(file.data(), "DDS ", 4) || Le32(file.data() + 12) != height ||
        Le32(file.data() + 16) != width) {
      return false;
    }
    image.width = width;
    image.height = height;
    image.rgba.assign(size_t(width) * height * 4, 0);
    const uint8_t* pixels = file.data() + 128;
    if (!std::memcmp(file.data() + 84, "DXT5", 4)) {
      if (file.size() < 128 + size_t(width / 4) * (height / 4) * kBlockSize) {
        return false;
      }
      for (uint32_t y = 0; y < height / 4; ++y) {
        for (uint32_t x = 0; x < width / 4; ++x) {
          uint8_t block[16][4];
          DecodeDxt5(pixels + (size_t(y) * (width / 4) + x) * kBlockSize, block);
          for (int i = 0; i < 16; ++i) {
            std::memcpy(image.rgba.data() + ((size_t(y) * 4 + i / 4) * width + x * 4 + i % 4) * 4,
                        block[i], 4);
          }
        }
      }
      return true;
    }
    // Uncompressed with 32 bits per pixel, BGRA.
    if (!(Le32(file.data() + 80) & 0x40) || Le32(file.data() + 88) != 32 ||
        file.size() < 128 + size_t(width) * height * 4) {
      return false;
    }
    for (size_t i = 0; i < size_t(width) * height; ++i) {
      image.rgba[i * 4] = pixels[i * 4 + 2];
      image.rgba[i * 4 + 1] = pixels[i * 4 + 1];
      image.rgba[i * 4 + 2] = pixels[i * 4];
      image.rgba[i * 4 + 3] = pixels[i * 4 + 3];
    }
    return true;
  }

  uint8_t* Guest(uint32_t physical_address) const { return base_ + 0xA0000000u + physical_address; }

  uint64_t HashGuest(uint32_t address, const Layout& layout) const {
    uint64_t hash = kHashSeed;
    for (uint32_t i = 0; i < layout.piece_count(); ++i) {
      hash = Hash(hash, Guest(address + i * layout.piece_stride()), layout.piece_size());
    }
    return hash;
  }

  void Write(uint32_t address, const Texture& texture, Style style) const {
    const std::vector<uint8_t>& data = texture.DataFor(style);
    const Layout& layout = texture.layout;
    for (uint32_t i = 0; i < layout.piece_count(); ++i) {
      uint8_t* destination = Guest(address + i * layout.piece_stride());
      const uint8_t* source = data.data() + size_t(i) * layout.piece_size();
      if (std::memcmp(destination, source, layout.piece_size())) {
        std::memcpy(destination, source, layout.piece_size());
      }
    }
  }

  // On the GPU emulation thread, when a texture is about to be loaded from the memory of the guest.
  void OnTextureLoad(const rex::graphics::GuestTextureLoad& load) {
    if (!load.is_dxt5 && !load.is_8888) {
      return;
    }
    Layout layout;
    layout.element_log2 = load.is_dxt5 ? kDxt5Log2 : k8888Log2;
    layout.blocks_x = load.is_dxt5 ? (load.width + 3) / 4 : load.width;
    layout.blocks_y = load.is_dxt5 ? (load.height + 3) / 4 : load.height;
    layout.tiled = load.tiled;
    if (!layouts_.count(layout)) {
      return;
    }
    const auto known = known_.find(HashGuest(load.physical_address, layout));
    if (known == known_.end()) {
      return;
    }
    {
      std::lock_guard<std::mutex> lock(mutex_);
      used_[load.physical_address] = known->second;
    }
    Write(load.physical_address, textures_[known->second], Style(style_.load()));
  }

  uint8_t* base_ = nullptr;
  std::filesystem::path settings_path_;
  uint32_t strings_ = 0;
  std::atomic<int> style_{int(Style::kX360)};
  // Constant after the initialization.
  std::vector<Texture> textures_;
  std::set<Layout> layouts_;
  std::unordered_map<uint64_t, size_t> known_;
  // Textures in the memory of the guest.
  std::mutex mutex_;
  std::map<uint32_t, size_t> used_;
};

ButtonIcons& Icons() { return ButtonIcons::Instance(); }

// Whether the cursor of the first player is in the added row.
bool buttons_row_selected = false;

// Fields of the object of the Options > Controls screen and of its arrays.
constexpr uint32_t kScreenPlayerVisible = 32;
constexpr uint32_t kScreenInitialized = 40;
constexpr uint32_t kScreenColumn = 362;
constexpr uint32_t kScreenRow = 364;
constexpr uint32_t kScreenSprites = 644;
constexpr uint32_t kScreenTexts = 648;
constexpr uint32_t kScreenSelectedColors = 660;
constexpr uint32_t kScreenNormalColors = 672;
constexpr uint32_t kScreenDialog = 684;
constexpr uint32_t kScreenSound = 704;
constexpr uint32_t kTextSize = 164;
constexpr uint32_t kTextVisible = 4;
constexpr uint32_t kTextX = 24;
constexpr uint32_t kTextY = 28;
constexpr uint32_t kTextColors = 60;
constexpr uint32_t kTextString = 108;
constexpr uint32_t kSpriteSize = 180;
constexpr uint32_t kCursorSprite = 24;
// Text of "Default settings" for the first player, has the style needed for the new ones. The array
// has room for 55 texts, the screen uses only 20.
constexpr uint32_t kTemplateText = 18;
constexpr uint32_t kLabelText = 20;
constexpr uint32_t kValueText = 21;
// Text of every cell: [player][row][column].
constexpr uint32_t kCellTextTable = 0x8266FF48;

void SetTextColors(uint8_t* base, uint32_t text, uint32_t screen, bool selected) {
  const uint32_t colors = screen + (selected ? kScreenSelectedColors : kScreenNormalColors);
  const uint32_t top = REX_LOAD_U32(colors);
  const uint32_t bottom = REX_LOAD_U32(colors + 4);
  REX_STORE_U32(text + kTextColors, top);
  REX_STORE_U32(text + kTextColors + 4, top);
  REX_STORE_U32(text + kTextColors + 8, bottom);
  REX_STORE_U32(text + kTextColors + 12, bottom);
}

void UpdateButtonsRow(uint8_t* base, uint32_t screen) {
  const uint32_t texts = REX_LOAD_U32(screen + kScreenTexts);
  if (!texts || REX_LOAD_U32(texts + 4) <= kValueText) {
    return;
  }
  const uint32_t data = REX_LOAD_U32(texts + 8);
  const uint32_t source = data + kTemplateText * kTextSize;
  if (!data || !REX_LOAD_U32(source)) {
    return;
  }
  Icons().UpdateStrings();
  constexpr struct {
    uint32_t index;
    float x;
  } kTexts[] = {{kLabelText, 168.0f}, {kValueText, 516.0f}};
  for (const auto& item : kTexts) {
    const uint32_t text = data + item.index * kTextSize;
    for (uint32_t offset = 0; offset < kTextSize; offset += 4) {
      const uint32_t word = REX_LOAD_U32(source + offset);
      REX_STORE_U32(text + offset, word);
    }
    PPCRegister value;
    value.f32 = item.x;
    REX_STORE_U32(text + kTextX, value.u32);
    value.f32 = 365.0f;
    REX_STORE_U32(text + kTextY, value.u32);
    const uint32_t string =
        item.index == kLabelText ? Icons().label_string() : Icons().value_string();
    REX_STORE_U32(text + kTextString, string);
    SetTextColors(base, text, screen, buttons_row_selected);
  }
  if (!buttons_row_selected) {
    return;
  }
  // The cursor of the game is designed for the cells, show the selection only with colors.
  const uint32_t cell = std::min<uint32_t>(REX_LOAD_U8(screen + kScreenRow), 4u) * 2 +
                        std::min<uint32_t>(REX_LOAD_U8(screen + kScreenColumn), 1u);
  const uint32_t cell_text = REX_LOAD_U32(kCellTextTable + cell * 4);
  if (cell_text < kLabelText) {
    SetTextColors(base, data + cell_text * kTextSize, screen, false);
  }
  const uint32_t sprites = REX_LOAD_U32(screen + kScreenSprites);
  if (sprites && REX_LOAD_U16(sprites + 10) > kCursorSprite) {
    const uint32_t sprite = REX_LOAD_U32(sprites) + kCursorSprite * kSpriteSize;
    PPCRegister outside;
    outside.f32 = -2000.0f;
    REX_STORE_U32(sprite + 84, outside.u32);
    REX_STORE_U32(sprite + 128, outside.u32);
  }
}

}  // namespace

void InitializeButtonIcons(rex::Runtime& runtime, const std::filesystem::path& game_root,
                           const std::filesystem::path& executable_dir,
                           const std::filesystem::path& user_data_dir) {
  Icons().Initialize(runtime, game_root, executable_dir, user_data_dir);
}

}  // namespace rb1

// Per-frame update of the Options > Controls screen.
// r3 - screen.
extern "C" REX_FUNC(sub_8237CE50) {
  const uint32_t screen = ctx.r3.u32;
  const bool enabled = rb1::Icons().initialized() && REXCVAR_GET(buttons_option);
  // The added texts exist only during the update, which draws them: the texts of the screen are
  // destroyed later in ways not suitable for them.
  if (enabled && REX_LOAD_U32(screen + rb1::kScreenPlayerVisible)) {
    rb1::UpdateButtonsRow(base, screen);
  }
  __imp__sub_8237CE50(ctx, base);
  if (!enabled) {
    return;
  }
  if (!REX_LOAD_U32(screen + rb1::kScreenInitialized)) {
    rb1::buttons_row_selected = false;
  }
  if (REX_LOAD_U32(screen + rb1::kScreenPlayerVisible)) {
    // Again for what the update has changed.
    rb1::UpdateButtonsRow(base, screen);
  }
  const uint32_t texts = REX_LOAD_U32(screen + rb1::kScreenTexts);
  if (texts && REX_LOAD_U32(texts + 4) > rb1::kValueText) {
    const uint32_t data = REX_LOAD_U32(texts + 8);
    if (data) {
      for (uint32_t index : {rb1::kLabelText, rb1::kValueText}) {
        for (uint32_t offset = 0; offset < rb1::kTextSize; offset += 4) {
          REX_STORE_U32(data + index * rb1::kTextSize + offset, 0u);
        }
      }
    }
  }
}

// Navigation in the Options > Controls screen.
// r3 - screen, r4 - action (1 - up, 2 - down, 3 - left, 4 - right, 5 - confirm, 6 - cancel),
// r5 - player.
extern "C" REX_FUNC(sub_8237A6A0) {
  const uint32_t screen = ctx.r3.u32;
  const uint32_t action = ctx.r4.u32 & 0xFFFF;
  const uint32_t player = ctx.r5.u32 & 0xFFFF;
  if (player || !action || !rb1::Icons().initialized() || !REXCVAR_GET(buttons_option) ||
      REX_LOAD_U32(screen + rb1::kScreenDialog)) {
    __imp__sub_8237A6A0(ctx, base);
    return;
  }

  const uint32_t row = REX_LOAD_U8(screen + rb1::kScreenRow);
  int sound = -1;
  if (!rb1::buttons_row_selected) {
    // The row is between the shoulder buttons and the face buttons, next to the picture.
    if ((action == 2 && row == 1) || (action == 1 && row == 2)) {
      rb1::buttons_row_selected = true;
      sound = 1;
    }
  } else if (action == 1 || action == 2) {
    rb1::buttons_row_selected = false;
    REX_STORE_U8(screen + rb1::kScreenRow, uint8_t(action == 1 ? 1 : 2));
    rex::CallFrame frame(ctx);
    frame.ctx.r3.u64 = screen;
    frame.ctx.r4.u64 = 0;
    sub_8237F640(frame, base);
    sound = 1;
  } else if (action == 3 || action == 4 || action == 5) {
    rb1::Icons().ChangeStyle(action == 3 ? -1 : 1);
    sound = action == 5 ? 3 : 1;
  } else {
    rb1::buttons_row_selected = false;
  }

  if (sound >= 0) {
    rex::CallFrame frame(ctx);
    frame.ctx.r3.u64 = REX_LOAD_U32(screen + rb1::kScreenSound);
    frame.ctx.r4.u64 = 10;
    frame.ctx.r5.u64 = uint32_t(sound);
    frame.ctx.r6.u64 = 0;
    sub_822A59F8(frame, base);
    return;
  }
  __imp__sub_8237A6A0(ctx, base);
}
