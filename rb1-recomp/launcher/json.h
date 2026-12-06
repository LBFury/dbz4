// A small JSON reader, enough for the answers of the GitHub API and version.json.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace launcher {

struct Json {
  enum class Type { kNull, kBool, kNumber, kString, kArray, kObject };
  Type type = Type::kNull;
  bool boolean = false;
  double number = 0.0;
  std::string string;
  std::vector<Json> array;
  // The members of an object: names and values in the same order. (A vector of pairs with Json
  // inside can't be declared here: Json is still incomplete for libstdc++.)
  std::vector<std::string> names;
  std::vector<Json> values;

  const Json* Get(const std::string& key) const {
    for (size_t i = 0; i < names.size() && i < values.size(); ++i) {
      if (names[i] == key) return &values[i];
    }
    return nullptr;
  }
  std::string Str(const std::string& key) const {
    const Json* value = Get(key);
    return value && value->type == Type::kString ? value->string : std::string();
  }
  double Num(const std::string& key) const {
    const Json* value = Get(key);
    return value && value->type == Type::kNumber ? value->number : 0.0;
  }

  static bool Parse(const std::string& text, Json& out) {
    size_t position = 0;
    if (!ParseValue(text, position, out, 0)) return false;
    SkipSpace(text, position);
    return position == text.size();
  }

 private:
  static void SkipSpace(const std::string& s, size_t& p) {
    while (p < s.size() && (s[p] == ' ' || s[p] == '\n' || s[p] == '\r' || s[p] == '\t')) ++p;
  }

  static void AppendUtf8(std::string& out, uint32_t code) {
    if (code < 0x80) {
      out += char(code);
    } else if (code < 0x800) {
      out += char(0xC0 | (code >> 6));
      out += char(0x80 | (code & 0x3F));
    } else if (code < 0x10000) {
      out += char(0xE0 | (code >> 12));
      out += char(0x80 | ((code >> 6) & 0x3F));
      out += char(0x80 | (code & 0x3F));
    } else {
      out += char(0xF0 | (code >> 18));
      out += char(0x80 | ((code >> 12) & 0x3F));
      out += char(0x80 | ((code >> 6) & 0x3F));
      out += char(0x80 | (code & 0x3F));
    }
  }

  static bool Hex4(const std::string& s, size_t& p, uint32_t& code) {
    if (p + 4 > s.size()) return false;
    code = 0;
    for (int i = 0; i < 4; ++i) {
      const char c = s[p++];
      code <<= 4;
      if (c >= '0' && c <= '9') code |= uint32_t(c - '0');
      else if (c >= 'a' && c <= 'f') code |= uint32_t(c - 'a' + 10);
      else if (c >= 'A' && c <= 'F') code |= uint32_t(c - 'A' + 10);
      else return false;
    }
    return true;
  }

  static bool ParseString(const std::string& s, size_t& p, std::string& out) {
    if (p >= s.size() || s[p] != '"') return false;
    ++p;
    while (p < s.size()) {
      const char c = s[p++];
      if (c == '"') return true;
      if (c != '\\') {
        out += c;
        continue;
      }
      if (p >= s.size()) return false;
      const char escape = s[p++];
      switch (escape) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case '/': case '\\': case '"': out += escape; break;
        case 'u': {
          uint32_t code = 0;
          if (!Hex4(s, p, code)) return false;
          if (code >= 0xD800 && code < 0xDC00 && p + 6 <= s.size() && s[p] == '\\' &&
              s[p + 1] == 'u') {
            p += 2;
            uint32_t low = 0;
            if (!Hex4(s, p, low)) return false;
            code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
          }
          AppendUtf8(out, code);
          break;
        }
        default:
          return false;
      }
    }
    return false;
  }

  static bool ParseValue(const std::string& s, size_t& p, Json& out, int depth) {
    SkipSpace(s, p);
    if (depth > 64 || p >= s.size()) return false;
    const char c = s[p];
    if (c == '{') {
      out.type = Type::kObject;
      ++p;
      SkipSpace(s, p);
      if (p < s.size() && s[p] == '}') return ++p, true;
      for (;;) {
        SkipSpace(s, p);
        std::string key;
        if (!ParseString(s, p, key)) return false;
        SkipSpace(s, p);
        if (p >= s.size() || s[p] != ':') return false;
        ++p;
        Json value;
        if (!ParseValue(s, p, value, depth + 1)) return false;
        out.names.push_back(std::move(key));
        out.values.push_back(std::move(value));
        SkipSpace(s, p);
        if (p < s.size() && s[p] == ',') {
          ++p;
          continue;
        }
        if (p < s.size() && s[p] == '}') return ++p, true;
        return false;
      }
    }
    if (c == '[') {
      out.type = Type::kArray;
      ++p;
      SkipSpace(s, p);
      if (p < s.size() && s[p] == ']') return ++p, true;
      for (;;) {
        Json value;
        if (!ParseValue(s, p, value, depth + 1)) return false;
        out.array.push_back(std::move(value));
        SkipSpace(s, p);
        if (p < s.size() && s[p] == ',') {
          ++p;
          continue;
        }
        if (p < s.size() && s[p] == ']') return ++p, true;
        return false;
      }
    }
    if (c == '"') {
      out.type = Type::kString;
      return ParseString(s, p, out.string);
    }
    if (s.compare(p, 4, "true") == 0) {
      out.type = Type::kBool;
      out.boolean = true;
      p += 4;
      return true;
    }
    if (s.compare(p, 5, "false") == 0) {
      out.type = Type::kBool;
      p += 5;
      return true;
    }
    if (s.compare(p, 4, "null") == 0) {
      p += 4;
      return true;
    }
    const char* begin = s.c_str() + p;
    char* end = nullptr;
    out.number = std::strtod(begin, &end);
    if (end == begin) return false;
    out.type = Type::kNumber;
    p += size_t(end - begin);
    return true;
  }
};

}  // namespace launcher
