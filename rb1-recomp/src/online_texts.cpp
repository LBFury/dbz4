#include "online_texts.h"

#include <algorithm>
#include <cstring>
#include <string>

namespace rb1 {

namespace {

constexpr std::u16string_view kOldNames[] = {u"Xbox LIVE", u"XBOX LIVE", u"Xbox Live"};
constexpr std::u16string_view kNewName = u"Steam";

uint32_t Be32(const uint8_t* p) {
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

void SetBe32(uint8_t* p, uint32_t value) {
  p[0] = uint8_t(value >> 24);
  p[1] = uint8_t(value >> 16);
  p[2] = uint8_t(value >> 8);
  p[3] = uint8_t(value);
}

uint32_t Le32(const uint8_t* p) {
  return uint32_t(p[3]) << 24 | uint32_t(p[2]) << 16 | uint32_t(p[1]) << 8 | p[0];
}

void SetLe32(uint8_t* p, uint32_t value) {
  p[0] = uint8_t(value);
  p[1] = uint8_t(value >> 8);
  p[2] = uint8_t(value >> 16);
  p[3] = uint8_t(value >> 24);
}

// A text of UTF-16 (little endian unless marked big endian) changed in place. Returns its new size.
size_t ReplaceInText(uint8_t* text, size_t size) {
  const bool big_endian = size >= 2 && text[0] == 0xFE && text[1] == 0xFF;
  std::u16string string(size / 2, u'\0');
  for (size_t i = 0; i < string.size(); ++i) {
    string[i] = big_endian ? char16_t(text[2 * i] << 8 | text[2 * i + 1])
                           : char16_t(text[2 * i] | text[2 * i + 1] << 8);
  }
  bool changed = false;
  for (const std::u16string_view old_name : kOldNames) {
    for (size_t position = 0; (position = string.find(old_name, position)) != std::u16string::npos;
         position += kNewName.size()) {
      string.replace(position, old_name.size(), kNewName);
      changed = true;
    }
  }
  if (!changed) {
    return size;
  }
  const size_t new_size = string.size() * 2;
  std::memset(text, 0, size);
  for (size_t i = 0; i < string.size(); ++i) {
    text[2 * i + (big_endian ? 0 : 1)] = uint8_t(string[i] >> 8);
    text[2 * i + (big_endian ? 1 : 0)] = uint8_t(string[i]);
  }
  return new_size;
}

// The texts of an STPK and the packs in it, changed in place (the texts only get shorter).
bool ReplaceInPack(uint8_t* pack, size_t size, int depth) {
  if (size < 16 || std::memcmp(pack, "STPK", 4) || depth > 8) {
    return false;
  }
  const uint32_t count = Be32(pack + 8);
  if (16 + size_t(count) * 48 > size) {
    return false;
  }
  bool changed = false;
  for (uint32_t i = 0; i < count; ++i) {
    uint8_t* entry = pack + 16 + size_t(i) * 48;
    const uint32_t offset = Be32(entry), entry_size = Be32(entry + 4);
    if (offset > size || entry_size > size - offset) {
      continue;
    }
    uint8_t* child = pack + offset;
    if (entry_size >= 4 && !std::memcmp(child, "STPK", 4)) {
      changed |= ReplaceInPack(child, entry_size, depth + 1);
      continue;
    }
    const char* name = reinterpret_cast<const char*>(entry + 16);
    const std::string_view name_view(name, strnlen(name, 32));
    if (name_view.size() > 4 && name_view.substr(name_view.size() - 4) == ".txt") {
      const size_t new_size = ReplaceInText(child, entry_size);
      if (new_size != entry_size) {
        SetBe32(entry + 4, uint32_t(new_size));
        changed = true;
      }
    }
  }
  return changed;
}

// The LZ of the blocks: a byte with a length in its upper 7 bits, followed by as many bytes, or if
// odd, by how far back (1 to 255 bytes) to copy them from in the same block.
void CompressBlock(const uint8_t* block, size_t size, std::vector<uint8_t>& out) {
  size_t literals = 0;
  auto flush = [&](size_t until) {
    while (literals < until) {
      const size_t count = std::min<size_t>(127, until - literals);
      out.push_back(uint8_t(count << 1));
      out.insert(out.end(), block + literals, block + literals + count);
      literals += count;
    }
  };
  size_t i = 0;
  while (i < size) {
    const size_t longest = std::min<size_t>(127, size - i);
    size_t best = 0, distance = 0;
    for (size_t j = i, lowest = i > 255 ? i - 255 : 0; j-- > lowest;) {
      if (block[j] != block[i]) {
        continue;
      }
      size_t length = 1;
      while (length < longest && block[j + length] == block[i + length]) {
        ++length;
      }
      if (length > best) {
        best = length;
        distance = i - j;
        if (length == longest) {
          break;
        }
      }
    }
    if (best >= 3) {
      flush(i);
      out.push_back(uint8_t(best << 1 | 1));
      out.push_back(uint8_t(distance));
      i += best;
      literals = i;
    } else {
      ++i;
    }
  }
  flush(size);
}

// The LZ of a block, decompressed at the end of out. False if it's broken.
bool DecompressBlock(const uint8_t* source, const uint8_t* end, std::vector<uint8_t>& out) {
  const size_t start = out.size();
  while (source < end) {
    const uint8_t value = *source++;
    size_t length = value >> 1;
    if (value & 1) {
      if (source == end || !*source || *source > out.size() - start) {
        return false;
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
  return true;
}

}  // namespace

bool MayNameXboxLive(std::string_view file_name) {
  // The texts of the menus, the messages and the achievements, in each language.
  for (std::string_view prefix : {"system_font_common_", "dbz_font_", "attention"}) {
    if (file_name.substr(0, prefix.size()) == prefix) {
      return true;
    }
  }
  return false;
}

std::vector<uint8_t> ReplaceXboxLive(const std::vector<uint8_t>& file) {
  if (file.size() >= 16 && !std::memcmp(file.data(), "STPK", 4)) {
    std::vector<uint8_t> pack = file;
    return ReplaceInPack(pack.data(), pack.size(), 0) ? pack : std::vector<uint8_t>();
  }
  if (file.size() < 32 || std::memcmp(file.data(), "STPZ", 4) ||
      std::memcmp(file.data() + 16, "0DCS", 4)) {
    return {};
  }
  // The blocks, decompressed one after another.
  struct Block {
    size_t position;  // In the file.
    size_t size;      // In the file, with the header.
    size_t start;     // In the decompressed data.
  };
  std::vector<Block> blocks;
  std::vector<uint8_t> data;
  const size_t total = Le32(file.data() + 20);
  data.reserve(total);
  size_t position = 32;
  while (data.size() < total) {
    if (position + 16 > file.size() || std::memcmp(file.data() + position, "0LCS", 4)) {
      return {};
    }
    const size_t size = Le32(file.data() + position + 8);
    if (size < 16 || size > file.size() - position) {
      return {};
    }
    blocks.push_back({position, size, data.size()});
    if (!DecompressBlock(file.data() + position + 16, file.data() + position + size, data) ||
        data.size() - blocks.back().start != Le32(file.data() + position + 4)) {
      return {};
    }
    position += size;
  }
  const std::vector<uint8_t> original = data;
  if (!ReplaceInPack(data.data(), data.size(), 0)) {
    return {};
  }
  // The blocks that changed compressed again, the others as they are.
  std::vector<uint8_t> out(file.begin(), file.begin() + 32);
  for (size_t i = 0; i < blocks.size(); ++i) {
    const size_t start = blocks[i].start;
    const size_t end = i + 1 < blocks.size() ? blocks[i + 1].start : data.size();
    if (std::equal(data.begin() + start, data.begin() + end, original.begin() + start)) {
      out.insert(out.end(), file.begin() + blocks[i].position,
                 file.begin() + blocks[i].position + blocks[i].size);
      continue;
    }
    const size_t header = out.size();
    out.insert(out.end(), file.begin() + blocks[i].position,
               file.begin() + blocks[i].position + 16);
    CompressBlock(data.data() + start, end - start, out);
    SetLe32(out.data() + header + 8, uint32_t(out.size() - header));
  }
  if (out.size() > file.size()) {
    return {};
  }
  SetLe32(out.data() + 24, uint32_t(out.size() - 16));
  out.resize(file.size(), 0);
  return out;
}

}  // namespace rb1
