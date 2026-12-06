#include "display_options.h"

#include "generated/rb1_init.h"

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/memory.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>
#include <rex/ui/display_info.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

REXCVAR_DECLARE(uint32_t, user_language);

namespace rb1 {
namespace {

// The cvars of the options, saved once changed in the menu. Not fullscreen_mode (an exclusive mode
// of the monitor), no longer in the menu: a value saved by an older version is ignored.
constexpr const char* kSavedCVars[] = {"fullscreen",       "vsync",
                                       "swap_post_effect", "present_effect",
                                       "resolution_scale", "draw_resolution_scale_x",
                                       "draw_resolution_scale_y", "draw_fps_limit"};

// Fields of the object of the Options screen (see the notes of button_icons.cpp).
constexpr uint32_t kScreenState = 340;  // Low 16 bits: 1 is the Screen panel.
constexpr uint32_t kScreenRow = 360;    // Row of the Screen panel, 0 to 3.
constexpr uint32_t kScreenClosing = 616;
constexpr uint32_t kScreenTransition = 621;
constexpr uint32_t kScreenSprites = 644;
constexpr uint32_t kScreenTexts = 648;
constexpr uint32_t kScreenDescription = 692;
constexpr uint32_t kScreenSound = 704;
constexpr uint32_t kStateScreen = 1;
// States entered from the Screen panel (brightness).
constexpr uint32_t kStateBrightness = 9;
constexpr uint32_t kStateBrightness2 = 11;

constexpr uint32_t kSpriteSize = 180;
constexpr uint32_t kRowHighlightSprite = 1;
// Labels, value highlight and YES / NO of the rows of the game.
constexpr uint32_t kFirstRowSprite = 2;
constexpr uint32_t kLastRowSprite = 12;

constexpr uint32_t kTextSize = 164;
constexpr uint32_t kMaxTexts = 10;
constexpr uint32_t kStringSize = 160;
constexpr uint32_t kDescriptionSize = 512;
// Default size of the font of the texts of the menus.
constexpr uint32_t kTextScale = 0x826FD740;

// Layout of the panel (1280x720).
constexpr int kRowsPerPage = 4;
constexpr float kRowHighlightY = 174.0f;
constexpr float kRowSpacing = 66.0f;
constexpr float kLabelX = 637.0f;
constexpr float kTextY = 189.0f;
constexpr float kValueCenterX = 1045.0f;
constexpr float kLabelWidth = 255.0f;
constexpr float kValueWidth = 235.0f;
constexpr float kPageX = 1148.0f;
constexpr float kPageY = 424.0f;

// Colors of the texts of the Options screen (ARGB): gradient from the top to the bottom, outline.
struct Colors {
  uint32_t top, bottom, outline;
};
constexpr Colors kNormalColors = {0xFFFFFFFF, 0xFFD8D8D8, 0xFF0A4485};
constexpr Colors kValueColors = {0xFFFFFECE, 0xFFFF6900, 0xFF1C1C1C};
// On the highlight of the selected row.
constexpr Colors kSelectedColors = {0xFF4A2A00, 0xFF2A1400, 0xFFFFFFFF};

enum class Option { kOutput, kVsync, kFpsLimit, kAntialiasing, kUpscaling, kInternal };

// Choices of the FPS limit: 15 to 60 in steps of 5 (60: no limit, draw_fps_limit 0).
constexpr int kFpsLimitMin = 15;
constexpr int kFpsLimitStep = 5;
constexpr int kFpsLimitChoices = 10;

bool Spanish() { return REXCVAR_GET(user_language) == 5; }

std::u16string Text(const char16_t* spanish, const char16_t* english) {
  return Spanish() ? spanish : english;
}

std::u16string Ascii(const std::string& text) { return std::u16string(text.begin(), text.end()); }

std::u16string Size(int width, int height) {
  return Ascii(std::to_string(width) + "x" + std::to_string(height));
}

struct Modes {
  std::vector<RexDisplayMode> list;
  RexDisplayMode desktop = {};
};

Modes GetModes() {
  Modes modes;
  modes.list.resize(256);
  const int32_t count = rex_get_display_modes(modes.list.data(), 256, &modes.desktop);
  modes.list.resize(size_t(std::clamp(count, 0, 256)));
  static bool logged = false;
  if (!logged && !modes.list.empty()) {
    logged = true;
    std::string text;
    for (const RexDisplayMode& mode : modes.list) {
      text += fmt::format(" {}x{}@{:.2f}", mode.width, mode.height, mode.refresh_rate);
    }
    REXLOG_INFO("Display options: {} modes of the monitor:{}", modes.list.size(), text);
  }
  return modes;
}

bool CVarTrue(const char* name) {
  const std::string value = rex::cvar::GetFlagByName(name);
  return value == "true" || value == "1";
}

int CVarInt(const char* name) { return std::atoi(rex::cvar::GetFlagByName(name).c_str()); }

// The draw resolution scale of the configuration (applied when the game starts).
// The scale the GPU will use when the game starts, chosen as TextureCache::GetConfigDrawResolutionScale
// does (1 is also the default value: it can't mean "not chosen").
int ConfiguredScale() {
  const bool shared = rex::cvar::HasNonDefaultValue("resolution_scale") &&
                      !rex::cvar::HasNonDefaultValue("draw_resolution_scale_x");
  return std::max(1, CVarInt(shared ? "resolution_scale" : "draw_resolution_scale_x"));
}

void SetCVar(const char* name, const std::string& value) {
  if (rex::cvar::GetFlagByName(name) == value) {
    return;
  }
  if (!rex::cvar::SetFlagByName(name, value)) {
    REXLOG_WARN("Display options: {} = {} was rejected", name, value);
  }
}

class DisplayOptions {
 public:
  void Initialize(rex::Runtime& runtime, const std::filesystem::path& user_data_dir) {
    settings_path_ = user_data_dir / "display.cfg";
    guest_ = runtime.memory()->SystemHeapAlloc(16 + kMaxTexts * (kTextSize + kStringSize) +
                                               kDescriptionSize);
    if (!guest_) {
      REXLOG_ERROR("Display options: no guest memory");
    }
  }

  bool initialized() const { return guest_ != 0; }

  // Per frame, from the dispatcher of the Options screen.
  void OnFrame(uint32_t state) {
    if (state == kStateScreen && last_state_ != kStateScreen && last_state_ != kStateBrightness &&
        last_state_ != kStateBrightness2) {
      BeginSession();
    }
    if (state != kStateScreen) {
      page_ = 0;
    }
    last_state_ = state;
  }

  int page() const { return page_; }

  // Input of the Screen panel. Returns whether it was handled.
  bool OnInput(PPCContext& ctx, uint8_t* base, uint32_t screen, uint32_t action) {
    const std::vector<Option> options = VisibleOptions();
    const int count = int(options.size());
    const int pages = (count + kRowsPerPage - 1) / kRowsPerPage;
    if (page_ == 0) {
      const uint32_t row = REX_LOAD_U8(screen + kScreenRow);
      if (count && ((action == 2 && row == 3) || (action == 1 && row == 0))) {
        if (Transition(ctx, base, screen)) {
          return true;
        }
        if (action == 2) {
          page_ = 1;
          row_ = 0;
        } else {
          page_ = pages;
          row_ = count - 1 - (pages - 1) * kRowsPerPage;
        }
        PlaySound(ctx, base, screen, 1);
        return true;
      }
      // Leaving the panel through a row of the game.
      if (action == 5 && row != 3) {
        Confirm();
      } else if (action == 6) {
        Cancel();
      }
      return false;
    }

    if (Transition(ctx, base, screen)) {
      return true;
    }
    row_ = std::clamp(row_, 0, std::max(0, std::min(kRowsPerPage, count - (page_ - 1) * kRowsPerPage) - 1));
    const int index = (page_ - 1) * kRowsPerPage + row_;
    switch (action) {
      case 1:
        if (row_ > 0) {
          --row_;
        } else if (page_ > 1) {
          --page_;
          row_ = kRowsPerPage - 1;
        } else {
          // Back to the last row of the game.
          page_ = 0;
          REX_STORE_U8(screen + kScreenRow, 3);
        }
        PlaySound(ctx, base, screen, 1);
        return true;
      case 2:
        if (index + 1 < count && row_ + 1 < kRowsPerPage) {
          ++row_;
        } else if (page_ < pages) {
          ++page_;
          row_ = 0;
        } else {
          page_ = 0;
          REX_STORE_U8(screen + kScreenRow, 0);
        }
        PlaySound(ctx, base, screen, 1);
        return true;
      case 3:
      case 4:
        if (index < count && Change(options[size_t(index)], action == 3 ? -1 : 1)) {
          PlaySound(ctx, base, screen, 2);
        }
        return true;
      case 5:
        Confirm();
        // The game closes the panel (row 3 would open the brightness instead).
        REX_STORE_U8(screen + kScreenRow, 0);
        return false;
      case 6:
        Cancel();
        REX_STORE_U8(screen + kScreenRow, 0);
        return false;
      default:
        return false;
    }
  }

  // Draws the page over the panel of the game, after its update.
  void Draw(PPCContext& ctx, uint8_t* base, uint32_t screen) {
    const std::vector<Option> options = VisibleOptions();
    const int count = int(options.size());
    if (!count) {
      return;
    }
    const int pages = 1 + (count + kRowsPerPage - 1) / kRowsPerPage;
    std::vector<TextSpec> texts;
    const std::u16string page_text = Ascii(std::to_string(page_ + 1) + "/" + std::to_string(pages));
    texts.push_back({page_text, kPageX, kPageY, true, kNormalColors, 100.0f, 0.7f});

    if (page_ > 0) {
      HideRowsOfTheGame(base, screen);
      for (int row = 0; row < kRowsPerPage; ++row) {
        const int index = (page_ - 1) * kRowsPerPage + row;
        if (index >= count) {
          break;
        }
        const Option option = options[size_t(index)];
        const float y = kTextY + kRowSpacing * float(row);
        const bool selected = row == row_;
        texts.push_back({Label(option), kLabelX, y, false,
                         selected ? kSelectedColors : kNormalColors, kLabelWidth, 1.0f});
        const Choices choices = GetChoices(option);
        std::u16string value;
        if (choices.current >= 0 && choices.current < int(choices.texts.size())) {
          value = choices.texts[size_t(choices.current)];
          if (choices.current > 0) {
            value = u"< " + value;
          }
          if (choices.current + 1 < int(choices.texts.size())) {
            value += u" >";
          }
        }
        texts.push_back({value, kValueCenterX, y, true, selected ? kSelectedColors : kValueColors,
                         kValueWidth, 1.0f});
      }
    }
    DrawTexts(ctx, base, screen, texts);
  }

  // The description of the selected row, after the game has set the one of its row.
  void Describe(PPCContext& ctx, uint8_t* base, uint32_t screen) {
    const std::vector<Option> options = VisibleOptions();
    const int index = (page_ - 1) * kRowsPerPage + row_;
    const uint32_t description = REX_LOAD_U32(screen + kScreenDescription);
    if (index < 0 || index >= int(options.size()) || !description) {
      return;
    }
    const uint32_t string = DescriptionString();
    WriteString(base, string, Description(options[size_t(index)]), kDescriptionSize);
    rex::CallFrame frame(ctx);
    frame.ctx.r3.u64 = description;
    frame.ctx.r4.u64 = string;
    frame.ctx.r5.u64 = 0;
    sub_8229C708(frame, base);
  }

 private:
  struct Choices {
    std::vector<std::u16string> texts;
    int current = -1;
  };

  struct TextSpec {
    std::u16string text;
    float x, y;
    bool centered;
    Colors colors;
    float max_width;
    float scale;
  };

  void BeginSession() {
    page_ = 0;
    row_ = 0;
    changed_ = false;
    snapshot_.clear();
    for (const char* name : kSavedCVars) {
      snapshot_.emplace_back(name, rex::cvar::GetFlagByName(name));
    }
    fullscreen_ = CVarTrue("fullscreen");
  }

  std::vector<Option> VisibleOptions() const {
    return {Option::kOutput,       Option::kVsync,     Option::kFpsLimit,
            Option::kAntialiasing, Option::kUpscaling, Option::kInternal};
  }

  std::u16string Label(Option option) const {
    switch (option) {
      case Option::kOutput:
        return Text(u"Modo de pantalla", u"Display mode");
      case Option::kVsync:
        return u"VSync";
      case Option::kFpsLimit:
        return Text(u"Límite de FPS", u"FPS limit");
      case Option::kAntialiasing:
        return Text(u"Antialiasing", u"Anti-aliasing");
      case Option::kUpscaling:
        return Text(u"Reescalado", u"Upscaling");
      case Option::kInternal:
        return Text(u"Resolución interna", u"Internal resolution");
    }
    return {};
  }

  std::u16string Description(Option option) const {
    switch (option) {
      case Option::kOutput:
        return Text(u"Ventana o pantalla completa (a la resolución del escritorio).\n"
                    u"Se aplica al confirmar.",
                    u"Window or fullscreen (at the resolution of the desktop).\n"
                    u"Applied when you confirm.");
      case Option::kVsync:
        return Text(u"Sincroniza la imagen con el monitor y evita los cortes.",
                    u"Synchronizes the picture with the monitor to avoid tearing.");
      case Option::kFpsLimit:
        return Text(u"Imágenes por segundo; el juego mantiene su velocidad. Menos de 60\n"
                    u"ahorra GPU y batería, pero algún efecto podría no verse.",
                    u"Frames per second; the game keeps its speed. Below 60 saves\n"
                    u"GPU power and battery, but some effect could be missing.");
      case Option::kAntialiasing:
        return Text(u"Suaviza los bordes de la imagen. FXAA apenas consume.",
                    u"Smooths the edges of the picture. FXAA is very light.");
      case Option::kUpscaling:
        return Text(u"Adaptación de la imagen al monitor.\n"
                    u"AMD FSR 1.0 y AMD CAS dan más nitidez que el bilineal.",
                    u"Scaling of the picture to the monitor.\n"
                    u"AMD FSR 1.0 and AMD CAS are sharper than bilinear.");
      case Option::kInternal: {
        uint32_t current = 1;
        rex_get_draw_resolution_scale(&current, nullptr);
        const bool pending = uint32_t(ConfiguredScale()) != current;
        return Text(u"Resolución a la que se dibuja el juego. Más alta exige más a la GPU.\n",
                    u"Resolution the game is drawn at. Higher needs a faster GPU.\n") +
               (pending ? Text(u"Se aplicará al reiniciar el juego.",
                               u"It will be applied when the game restarts.")
                        : Text(u"Se aplica al reiniciar el juego.",
                               u"Applied when the game restarts."));
      }
    }
    return {};
  }

  Choices GetChoices(Option option) const {
    Choices choices;
    switch (option) {
      case Option::kOutput:
        choices.texts = {Text(u"Ventana", u"Window"), Text(u"Pantalla completa", u"Fullscreen")};
        choices.current = fullscreen_ ? 1 : 0;
        break;
      case Option::kVsync:
        choices.texts = {Text(u"No", u"No"), Text(u"Sí", u"Yes")};
        choices.current = CVarTrue("vsync") ? 1 : 0;
        break;
      case Option::kFpsLimit: {
        for (int i = 0; i < kFpsLimitChoices; ++i) {
          const int fps = kFpsLimitMin + i * kFpsLimitStep;
          choices.texts.push_back(Ascii(std::to_string(fps)));
        }
        const int limit = CVarInt("draw_fps_limit");
        choices.current =
            limit <= 0 || limit >= kFpsLimitMin + (kFpsLimitChoices - 1) * kFpsLimitStep
                ? kFpsLimitChoices - 1
                : std::clamp((limit - kFpsLimitMin + kFpsLimitStep / 2) / kFpsLimitStep, 0,
                             kFpsLimitChoices - 2);
        break;
      }
      case Option::kAntialiasing: {
        choices.texts = {Text(u"No", u"Off"), u"FXAA", Text(u"FXAA extremo", u"FXAA extreme")};
        const std::string value = rex::cvar::GetFlagByName("swap_post_effect");
        choices.current = value == "fxaa" ? 1 : value == "fxaa_extreme" ? 2 : 0;
        break;
      }
      case Option::kUpscaling: {
        choices.texts = {Text(u"Bilineal", u"Bilinear"), u"AMD CAS", u"AMD FSR 1.0"};
        const std::string value = rex::cvar::GetFlagByName("present_effect");
        choices.current = value == "cas" ? 1 : value.rfind("fsr", 0) == 0 ? 2 : 0;
        break;
      }
      case Option::kInternal: {
        const int height = BaseHeight();
        const int count = MaxScale();
        for (int scale = 1; scale <= count; ++scale) {
          choices.texts.push_back(Size(1280 * scale, height * scale));
        }
        choices.current = std::clamp(ConfiguredScale(), 1, count) - 1;
        break;
      }
    }
    return choices;
  }

  // Height of the picture of the game, 720 unless it's extended (Vulkan).
  static int BaseHeight() {
    int height = CVarInt("picture_height");
    if (height <= 0) {
      height = 720;
      const Modes modes = GetModes();
      if (modes.desktop.width > 0 && modes.desktop.height > 0) {
        height = int((1280LL * modes.desktop.height + modes.desktop.width / 2) /
                     modes.desktop.width);
        if (height < 720 + 16) {
          height = 720;
        }
      }
    }
    return std::max(720, height) & ~15;
  }

  // The highest scale offered: what the GPU supports, and up to twice the width of the monitor
  // (more is only supersampling at a high cost).
  static int MaxScale() {
    uint32_t current = 1, max = 1;
    rex_get_draw_resolution_scale(&current, &max);
    const Modes modes = GetModes();
    int limit = int(max);
    if (modes.desktop.width > 0) {
      limit = std::min(limit, std::max(1, (2 * modes.desktop.width + 1279) / 1280));
    }
    return std::max({limit, int(current), ConfiguredScale(), 1});
  }

  bool Change(Option option, int direction) {
    const Choices choices = GetChoices(option);
    const int index = choices.current + direction;
    if (choices.current < 0 || index < 0 || index >= int(choices.texts.size())) {
      return false;
    }
    switch (option) {
      case Option::kOutput:
        fullscreen_ = index > 0;
        break;
      case Option::kVsync:
        SetCVar("vsync", index ? "true" : "false");
        break;
      case Option::kFpsLimit:
        SetCVar("draw_fps_limit", index >= kFpsLimitChoices - 1
                                      ? std::string("0")
                                      : std::to_string(kFpsLimitMin + index * kFpsLimitStep));
        break;
      case Option::kAntialiasing:
        SetCVar("swap_post_effect", index == 1 ? "fxaa" : index == 2 ? "fxaa_extreme" : "none");
        break;
      case Option::kUpscaling:
        SetCVar("present_effect", index == 1 ? "cas" : index == 2 ? "fsr" : "bilinear");
        break;
      case Option::kInternal: {
        const std::string scale = std::to_string(index + 1);
        SetCVar("resolution_scale", scale);
        SetCVar("draw_resolution_scale_x", scale);
        SetCVar("draw_resolution_scale_y", scale);
        break;
      }
    }
    changed_ = true;
    return true;
  }

  void Confirm() {
    if (!changed_) {
      return;
    }
    SetCVar("fullscreen", fullscreen_ ? "true" : "false");
    // Only what was chosen in this menu (now or before, loaded from the file), not the values of
    // the command line (such as the ones of a launcher) or the defaults.
    std::ofstream file(settings_path_);
    for (const char* name : kSavedCVars) {
      if (rex::cvar::GetFlagSource(name) == rex::cvar::Source::kRuntime) {
        file << name << ' ' << rex::cvar::GetFlagByName(name) << '\n';
      }
    }
    REXLOG_INFO("Display options saved to {}", settings_path_.string());
    changed_ = false;
    snapshot_.clear();
    for (const char* name : kSavedCVars) {
      snapshot_.emplace_back(name, rex::cvar::GetFlagByName(name));
    }
  }

  void Cancel() {
    for (const auto& [name, value] : snapshot_) {
      SetCVar(name.c_str(), value);
    }
    fullscreen_ = CVarTrue("fullscreen");
    changed_ = false;
  }

  // Runs the transition of the panel (as the game does before each input). Whether it's busy.
  static bool Transition(PPCContext& ctx, uint8_t* base, uint32_t screen) {
    rex::CallFrame frame(ctx);
    frame.ctx.r3.u64 = screen;
    sub_8237EB70(frame, base);
    return frame.ctx.r3.u32 != 0;
  }

  static void PlaySound(PPCContext& ctx, uint8_t* base, uint32_t screen, uint32_t sound) {
    rex::CallFrame frame(ctx);
    frame.ctx.r3.u64 = REX_LOAD_U32(screen + kScreenSound);
    frame.ctx.r4.u64 = 10;
    frame.ctx.r5.u64 = sound;
    frame.ctx.r6.u64 = 0;
    sub_822A59F8(frame, base);
  }

  static void StoreFloat(uint8_t* base, uint32_t address, float value) {
    PPCRegister v;
    v.f32 = value;
    REX_STORE_U32(address, v.u32);
  }

  // The rows of the game are laid out again by every update.
  static void HideRowsOfTheGame(uint8_t* base, uint32_t screen) {
    const uint32_t list = REX_LOAD_U32(screen + kScreenSprites);
    if (!list) {
      return;
    }
    const uint32_t sprites = REX_LOAD_U32(list);
    const uint32_t count = REX_LOAD_U16(list + 10);
    for (uint32_t i = kFirstRowSprite; i <= kLastRowSprite && i < count; ++i) {
      StoreFloat(base, sprites + i * kSpriteSize + 84, -2000.0f);
      StoreFloat(base, sprites + i * kSpriteSize + 128, -2000.0f);
    }
  }

  void MoveRowHighlight(uint8_t* base, uint32_t screen) const {
    const uint32_t list = REX_LOAD_U32(screen + kScreenSprites);
    if (!list || REX_LOAD_U16(list + 10) <= kRowHighlightSprite) {
      return;
    }
    const uint32_t sprite = REX_LOAD_U32(list) + kRowHighlightSprite * kSpriteSize;
    const float y = kRowHighlightY + kRowSpacing * float(row_);
    StoreFloat(base, sprite + 88, y);
    StoreFloat(base, sprite + 132, y);
  }

  // UTF-16LE with a byte order mark, like the texts of the game.
  static void WriteString(uint8_t* base, uint32_t address, const std::u16string& text,
                          uint32_t size) {
    uint8_t* destination = base + address;
    const size_t length = std::min(text.size(), size_t(size / 2 - 2));
    destination[0] = 0xFF;
    destination[1] = 0xFE;
    for (size_t i = 0; i <= length; ++i) {
      const char16_t c = i < length ? text[i] : u'\0';
      destination[2 + i * 2] = uint8_t(c);
      destination[3 + i * 2] = uint8_t(c >> 8);
    }
  }

  uint32_t List() const { return guest_; }
  uint32_t Record(uint32_t index) const { return guest_ + 16 + index * kTextSize; }
  uint32_t String(uint32_t index) const {
    return guest_ + 16 + kMaxTexts * kTextSize + index * kStringSize;
  }
  uint32_t DescriptionString() const {
    return guest_ + 16 + kMaxTexts * (kTextSize + kStringSize);
  }

  // Texts drawn like the ones of the game (as made by sub_8229D498), in a list of their own.
  void DrawTexts(PPCContext& ctx, uint8_t* base, uint32_t screen,
                 const std::vector<TextSpec>& texts) {
    if (page_ > 0) {
      MoveRowHighlight(base, screen);
    }
    PPCRegister scale;
    scale.u32 = REX_LOAD_U32(kTextScale);
    const uint32_t count = std::min<uint32_t>(uint32_t(texts.size()), kMaxTexts);
    for (uint32_t i = 0; i < count; ++i) {
      const TextSpec& spec = texts[i];
      const uint32_t record = Record(i);
      const uint32_t string = String(i);
      std::memset(base + record, 0, kTextSize);
      WriteString(base, string, spec.text, kStringSize);
      const float size = scale.f32 * spec.scale;
      float x = spec.x;
      if (spec.centered) {
        rex::CallFrame frame(ctx);
        frame.ctx.r3.u64 = string;
        frame.ctx.f1.f64 = size;
        sub_82418380(frame, base);
        x -= std::min(float(frame.ctx.f1.f64), spec.max_width) * 0.5f;
      }
      REX_STORE_U32(record + 0, 1u);   // Used.
      REX_STORE_U32(record + 4, 1u);   // Visible.
      StoreFloat(base, record + 24, x);
      StoreFloat(base, record + 28, spec.y);
      StoreFloat(base, record + 40, size);
      StoreFloat(base, record + 52, 1.0f);
      StoreFloat(base, record + 56, 2.0f);
      REX_STORE_U32(record + 60, spec.colors.top);
      REX_STORE_U32(record + 64, spec.colors.top);
      REX_STORE_U32(record + 68, spec.colors.bottom);
      REX_STORE_U32(record + 72, spec.colors.bottom);
      REX_STORE_U32(record + 76, spec.colors.outline);
      REX_STORE_U32(record + 80, uint32_t(spec.max_width));
      REX_STORE_U32(record + 108, string);
      REX_STORE_U32(record + 112, 13u);
    }
    const uint32_t game_list = REX_LOAD_U32(screen + kScreenTexts);
    REX_STORE_U32(List() + 0, game_list ? REX_LOAD_U32(game_list) : 0u);
    REX_STORE_U32(List() + 4, count);
    REX_STORE_U32(List() + 8, Record(0));
    REX_STORE_U32(List() + 12, 0u);
    rex::CallFrame frame(ctx);
    frame.ctx.r3.u64 = List();
    sub_8229D010(frame, base);
  }

  std::filesystem::path settings_path_;
  uint32_t guest_ = 0;
  uint32_t last_state_ = 0;
  // 0: the rows of the game; from 1 the added pages.
  int page_ = 0;
  int row_ = 0;
  bool changed_ = false;
  // The output, applied when confirmed.
  bool fullscreen_ = false;
  // The cvars when the panel opened, for cancelling.
  std::vector<std::pair<std::string, std::string>> snapshot_;
};

DisplayOptions& Options() {
  // Never destroyed, may still be used by other threads when the process is exiting.
  static DisplayOptions* options = new DisplayOptions();
  return *options;
}

}  // namespace

void LoadDisplaySettings(const std::filesystem::path& user_data_dir) {
  std::ifstream file(user_data_dir / "display.cfg");
  std::string line;
  while (std::getline(file, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    const size_t space = line.find(' ');
    if (space == std::string::npos) {
      continue;
    }
    const std::string name = line.substr(0, space);
    const std::string value = line.substr(space + 1);
    if (std::find(std::begin(kSavedCVars), std::end(kSavedCVars), name) == std::end(kSavedCVars)) {
      continue;
    }
    // The command line (such as the one of automatic tests) has priority.
    if (rex::cvar::GetFlagSource(name) >= rex::cvar::Source::kCommandLine) {
      continue;
    }
    // The ones of the GPU plugin (effects, internal resolution) are registered when it's loaded,
    // before the graphics are set up with them.
    if (!rex::cvar::SetFlagByNameOrDefer(name, value)) {
      REXLOG_WARN("display.cfg: {} = {} was rejected", name, value);
    }
  }
}

void InitializeDisplayOptions(rex::Runtime& runtime, const std::filesystem::path& user_data_dir) {
  Options().Initialize(runtime, user_data_dir);
}

}  // namespace rb1

// Per-frame input of the Options screen (calls the handler of the panel, sets the description).
// r3 - screen.
extern "C" REX_FUNC(sub_82378578) {
  const uint32_t screen = ctx.r3.u32;
  __imp__sub_82378578(ctx, base);
  auto& options = rb1::Options();
  if (!options.initialized()) {
    return;
  }
  const uint32_t state = REX_LOAD_U32(screen + rb1::kScreenState) & 0xFFFF;
  options.OnFrame(state);
  if (state == rb1::kStateScreen && options.page() > 0 &&
      !REX_LOAD_U8(screen + rb1::kScreenTransition) && !REX_LOAD_U32(screen + rb1::kScreenClosing)) {
    options.Describe(ctx, base, screen);
  }
}

// Input of the Options > Screen panel, every frame.
// r3 - screen, r4 - action (0 - none, 1 - up, 2 - down, 3 - left, 4 - right, 5 - confirm,
// 6 - cancel).
extern "C" REX_FUNC(sub_82379C60) {
  const uint32_t screen = ctx.r3.u32;
  const uint32_t action = ctx.r4.u32 & 0xFFFF;
  auto& options = rb1::Options();
  if (options.initialized() && action && options.OnInput(ctx, base, screen, action)) {
    return;
  }
  __imp__sub_82379C60(ctx, base);
}

// Per-frame update of the Options > Screen panel (and of its brightness).
// r3 - screen.
extern "C" REX_FUNC(sub_8237B4B8) {
  const uint32_t screen = ctx.r3.u32;
  __imp__sub_8237B4B8(ctx, base);
  auto& options = rb1::Options();
  if (options.initialized() &&
      (REX_LOAD_U32(screen + rb1::kScreenState) & 0xFFFF) == rb1::kStateScreen) {
    options.Draw(ctx, base, screen);
  }
}
