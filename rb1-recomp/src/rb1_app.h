#pragma once

#include "button_icons.h"
#include "discord_presence.h"
#include "display_options.h"
#include "manual_functions.h"
#include "update_check.h"
#include "virtual_afs.h"

#include <rex/filesystem.h>
#include <rex/cvar.h>
#include <rex/graphics/flags.h>
#include <rex/logging.h>
#include <rex/perf/counter.h>
#include <rex/rex_app.h>
#include <rex/system/flags.h>
#include <rex/system/function_dispatcher.h>
#include <rex/ui/flags.h>
#include <rex/ui/keybinds.h>
#include <rex/ui/virtual_key.h>

#include <array>
#include <cstdlib>
#include <memory>
#include <string_view>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace rb1 {

inline uint32_t DetectHostLanguage() {
#if defined(_WIN32)
  switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_JAPANESE:
      return 2;
    case LANG_GERMAN:
      return 3;
    case LANG_FRENCH:
      return 4;
    case LANG_SPANISH:
      return 5;
    case LANG_ITALIAN:
      return 6;
    case LANG_KOREAN:
      return 7;
    case LANG_CHINESE:
      return SUBLANGID(GetUserDefaultUILanguage()) == SUBLANG_CHINESE_TRADITIONAL ? 8 : 10;
    case LANG_PORTUGUESE:
      return 9;
    case LANG_POLISH:
      return 11;
    case LANG_RUSSIAN:
      return 12;
    default:
      break;
  }
#else
  // Set by Steam according to the language of the client.
  for (const char* variable : {"LC_ALL", "LC_MESSAGES", "LANG"}) {
    const char* value = std::getenv(variable);
    if (!value || !value[0]) continue;
    const std::string_view language(value);
    if (language.starts_with("ja")) return 2;
    if (language.starts_with("de")) return 3;
    if (language.starts_with("fr")) return 4;
    if (language.starts_with("es")) return 5;
    if (language.starts_with("it")) return 6;
    if (language.starts_with("ko")) return 7;
    if (language.starts_with("zh_TW") || language.starts_with("zh_HK")) return 8;
    if (language.starts_with("pt")) return 9;
    if (language.starts_with("zh")) return 10;
    if (language.starts_with("pl")) return 11;
    if (language.starts_with("ru")) return 12;
    break;
  }
#endif
  return 1;
}

}  // namespace rb1

class Rb1App : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(
      rex::ui::WindowedAppContext& context) {
    return std::unique_ptr<Rb1App>(new Rb1App(context, "rb1", PPCImageConfig));
  }

 protected:
  void OnPreSetup(rex::RuntimeConfig& config) override {
    // A newer version on GitHub? (Only in releases: they have version.json.)
    rb1::OfferUpdateBeforeStart();

    // The Xenos D3D12 plugin is staged beside rb1.exe by CMake.  Selecting it
    // here avoids the SDK's optional/headless default (which otherwise yields
    // a black window and no guest presentation).
    // Use a versioned loader name so a stale Windows process holding an older
    // plugin DLL can't prevent a safe in-place update of the portable build.
    config.gpu_plugin = "xenos-rb1";

    // Let the host scheduler distribute RB1's loader, graphics and gameplay
    // workers across the available CPU cores. The SDK defaults are designed
    // for this; mirroring the Xbox per-core pinning makes frontend and combat
    // frame pacing needlessly CPU-bound on modern PCs.
    REXCVAR_SET(ignore_thread_priorities, true);
    REXCVAR_SET(ignore_thread_affinities, true);
    // Match the Xbox behavior: the title selects its language from the
    // profile / system language, rather than from its disc region.
#if defined(_WIN32)
    REXCVAR_SET(user_language, rb1::DetectHostLanguage());
#else
    // Consoles often run in a language different from that of the user's account,
    // so a language chosen in the configuration file has priority here.
    if (!rex::cvar::HasNonDefaultValue("user_language")) {
      REXCVAR_SET(user_language, rb1::DetectHostLanguage());
    }
#endif

    // The performance CVar is registered by the runtime DLL. Query it by
    // name here after TOML has been loaded, then forward it to the shared
    // writer. Defining a second copy in rb1.exe would leave F4 and the GPU
    // plugin observing different storage.
    // The options of the display chosen in the menu of the game (Options > Screen).
    rb1::LoadDisplaySettings(rex::filesystem::GetExecutableFolder() / "userdata");

    rex::perf::SetCsvLogPath(rex::cvar::GetFlagByName("perf_log_csv"));
    rex::cvar::RegisterChangeCallback(
        "perf_log_csv", [](std::string_view, std::string_view value) {
          rex::perf::SetCsvLogPath(std::string(value));
        });
  }

  void OnConfigurePaths(rex::PathConfig& paths) override {
    // Prefer a self-contained install (assets next to the executable), then
    // fall back to the repository layout used by the portable build output.
    const auto executable_dir = rex::filesystem::GetExecutableFolder();
    paths.user_data_root = executable_dir / "userdata";
    paths.cache_root = paths.user_data_root / "cache";
    const std::array<std::filesystem::path, 3> candidates = {
        executable_dir / "assets",
        executable_dir.parent_path() / "assets",
        executable_dir.parent_path().parent_path() / "assets",
    };
    for (const auto& candidate : candidates) {
      if (std::filesystem::is_directory(candidate / "data" / "X360" / "boot")) {
        paths.game_data_root = candidate;
        break;
      }
    }
  }

  void OnPostLoadXexImage() override {
    if (!runtime()->function_dispatcher()->SetFunction(0x8241F5B0, rb1::Sub8241F5B0)) {
      REXLOG_ERROR("Could not register RB1 callable entry 0x8241F5B0");
    }
    if (!runtime()->function_dispatcher()->SetFunction(0x824351B8, rb1::Sub824351B8)) {
      REXLOG_ERROR("Could not register RB1 callable entry 0x824351B8");
    }
  }

  void OnKeyDown(rex::ui::KeyEvent& event) override {
    const auto key = event.virtual_key();
    if (key == rex::ui::VirtualKey::kF11 ||
        (key == rex::ui::VirtualKey::kReturn && event.is_alt_pressed())) {
      // Apply the change directly as well as persisting the CVar. The change
      // callback is intentionally asynchronous on some SDL event paths, which
      // made Alt+Enter/F11 appear to do nothing in RB1 even though the value
      // in the configuration had changed.
      const bool new_fullscreen = window() ? !window()->IsFullscreen() : !REXCVAR_GET(fullscreen);
      if (window()) {
        window()->SetFullscreen(new_fullscreen);
      }
      REXCVAR_SET(fullscreen, new_fullscreen);
      event.set_handled(true);
      return;
    }
    rex::ui::ProcessKeyEvent(event);
  }

  void OnPostSetup() override {
    rb1::StartDiscordPresence();
    // This validates the extracted, editable layout before guest code begins
    // opening the AFS paths. The actual CreateFile hook is enabled after the
    // first RB1 codegen pass has supplied the title's CRT call addresses.
    // Installing the overlay validates all the archives, so they're checked
    // separately only to explain a failure.
    if (!rb1::InstallDirectoryAfsOverlay(*runtime(), game_data_root())) {
      const auto result = rb1::VirtualAfs::ValidateAssetTree(game_data_root());
      REXLOG_ERROR("Could not install the directory-backed AFS overlay: {}",
                   result.ok ? std::string("the device was not registered") : result.message);
      return;
    }
    REXLOG_INFO("Using directory-backed AFS resources from {}", game_data_root().string());
    const auto executable_dir = rex::filesystem::GetExecutableFolder();
    rb1::InitializeButtonIcons(*runtime(), game_data_root(), executable_dir,
                               executable_dir / "userdata");
    rb1::InitializeDisplayOptions(*runtime(), executable_dir / "userdata");
  }
};
