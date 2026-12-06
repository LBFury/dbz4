// rb1-launcher: prepares the game from the user's ISO, opens it, and installs the updates
// published on GitHub.
//
//   rb1-launcher [image.iso]        Main window (the ISO, if given, is installed at once).
//   rb1-launcher --check-update --game-pid N
//       Started by the game when it opens: ends at once (code 0) unless there is a newer
//       release; then it asks. "Later": code 0, the game goes on. "Update now": it starts the
//       updater, which waits for the game to close, and ends with code 10 (the game closes).
//   rb1-launcher --update --url U --name N --size S --version V [--wait-pid N] [--then game|launcher]
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cctype>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_sdl3.h"
#include "install.h"
#include "platform.h"
#include "soft_renderer.h"
#include "update.h"

using namespace launcher;

namespace {

constexpr int kUpdateAccepted = 10;

enum class Mode { kMain, kOffer, kUpdate };

struct State {
  Mode mode = Mode::kMain;
  float scale = 1.0f;
  VersionInfo version;
  bool has_version = false;
  int64_t game_pid = 0;

  // Main window.
  bool installed = false;
  Task install;
  std::thread worker;
  std::mutex chosen_mutex;
  std::string chosen;  // An ISO chosen in the dialog (another thread) or dropped on the window.
  std::string message;
  bool message_is_error = false;

  // Checking for updates from the main window: 0 idle, 1 checking, 2 found, 3 none, 4 error.
  std::atomic<int> check{0};
  std::thread check_thread;
  std::string check_error;

  // An update found (offer).
  Release release;
  // Updating.
  UpdateRequest request;
  Task update;

  // An ISO next to the game or in the downloads (without a file dialog, as in the game mode of
  // SteamOS, it's enough to leave it there).
  std::string found_iso;

  bool quit = false;
  int exit_code = 0;
  bool focus_set = false;
};

std::string FindIso() {
  std::vector<fs::path> folders = {ExeDir(), ExeDir().parent_path()};
#if defined(_WIN32)
  const char* home = std::getenv("USERPROFILE");
#else
  const char* home = std::getenv("HOME");
#endif
  if (home && *home) {
    folders.push_back(FromUtf8(home) / "Downloads");
    folders.push_back(FromUtf8(home) / "Descargas");
  }
  fs::path best;
  int best_score = -1;
  for (const fs::path& folder : folders) {
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(folder, error)) {
      std::string name = ToUtf8(entry.path().filename());
      for (char& c : name) c = char(std::tolower(static_cast<unsigned char>(c)));
      if (name.size() < 5 || name.compare(name.size() - 4, 4, ".iso") != 0) continue;
      if (!entry.is_regular_file(error) || entry.file_size(error) < 1000000000ull) continue;
      const int score = name.find("raging") != std::string::npos ? 1 : 0;
      if (score > best_score) {
        best = entry.path();
        best_score = score;
      }
    }
  }
  return best.empty() ? std::string() : ToUtf8(best);
}

bool DetectSpanish() {
  int count = 0;
  SDL_Locale** locales = SDL_GetPreferredLocales(&count);
  bool spanish = false;
  if (locales && count > 0 && locales[0]->language) {
    spanish = std::string(locales[0]->language) == "es";
  }
  SDL_free(locales);
  return spanish;
}

void LoadFonts(float scale) {
  ImGuiIO& io = ImGui::GetIO();
  const char* candidates[] = {
#if defined(_WIN32)
      "C:\\Windows\\Fonts\\segoeui.ttf",
      "C:\\Windows\\Fonts\\arial.ttf",
#else
      "/usr/share/fonts/noto/NotoSans-Regular.ttf",
      "/usr/share/fonts/TTF/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
      "/usr/share/fonts/google-noto/NotoSans-Regular.ttf",
      "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
      "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
#endif
  };
  for (const char* path : candidates) {
    std::error_code error;
    if (fs::exists(path, error) && io.Fonts->AddFontFromFileTTF(path, 19.0f * scale)) return;
  }
  ImFontConfig config;
  config.SizePixels = 16.0f * scale;
  io.Fonts->AddFontDefault(&config);
}

void SetStyle(float scale) {
  ImGui::StyleColorsDark();
  ImGuiStyle& style = ImGui::GetStyle();
  style.WindowRounding = 0.0f;
  style.FrameRounding = 6.0f;
  style.FramePadding = ImVec2(14.0f, 8.0f);
  style.ItemSpacing = ImVec2(10.0f, 10.0f);
  style.WindowPadding = ImVec2(24.0f, 20.0f);
  ImVec4* colors = style.Colors;
  colors[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.09f, 0.14f, 1.0f);
  colors[ImGuiCol_Button] = ImVec4(0.85f, 0.38f, 0.05f, 1.0f);
  colors[ImGuiCol_ButtonHovered] = ImVec4(0.97f, 0.52f, 0.12f, 1.0f);
  colors[ImGuiCol_ButtonActive] = ImVec4(0.70f, 0.30f, 0.03f, 1.0f);
  colors[ImGuiCol_PlotHistogram] = ImVec4(0.97f, 0.62f, 0.10f, 1.0f);
  colors[ImGuiCol_FrameBg] = ImVec4(0.16f, 0.19f, 0.27f, 1.0f);
  colors[ImGuiCol_NavCursor] = ImVec4(1.0f, 0.85f, 0.25f, 1.0f);
  colors[ImGuiCol_Separator] = ImVec4(0.30f, 0.34f, 0.45f, 1.0f);
  style.ScaleAllSizes(scale);
}

void Title(const char* text, float scale) {
  ImGui::PushFont(nullptr, 30.0f * scale);
  ImGui::TextColored(ImVec4(1.0f, 0.70f, 0.20f, 1.0f), "%s", text);
  ImGui::PopFont();
}

bool Button(const std::string& text, bool enabled = true) {
  ImGui::BeginDisabled(!enabled);
  const bool pressed = ImGui::Button(text.c_str());
  ImGui::EndDisabled();
  return pressed;
}

void ProgressBlock(Task& task) {
  ImGui::TextWrapped("%s", task.Stage().c_str());
  ImGui::ProgressBar(task.fraction.load(), ImVec2(-1.0f, 0.0f));
}

void OnFileChosen(void* userdata, const char* const* files, int) {
  State& state = *static_cast<State*>(userdata);
  if (files && files[0]) {
    std::lock_guard<std::mutex> lock(state.chosen_mutex);
    state.chosen = files[0];
  }
}

void StartInstall(State& state, const std::string& iso) {
  if (state.install.running) return;
  if (state.worker.joinable()) state.worker.join();
  state.install.fraction = 0.0f;
  state.install.finished = false;
  state.install.failed = false;
  state.install.running = true;
  state.message.clear();
  state.worker = std::thread([&state, iso] {
    InstallFromIso(FromUtf8(iso), ExeDir(), state.install);
    state.install.running = false;
  });
}

void StartUpdater(State& state, int64_t wait_pid, const char* then) {
  Start({ToUtf8(ExePath()), "--update", "--url", state.release.asset_url, "--name",
         state.release.asset_name, "--size", std::to_string(state.release.asset_size), "--version",
         state.release.version, "--wait-pid", std::to_string(wait_pid), "--then", then});
}

void DrawUpdateInfo(State& state) {
  ImGui::TextWrapped("%s", (L("Versión ", "Version ") + state.release.version +
                            (state.has_version ? L(" (tienes la ", " (you have ") +
                                                     state.version.version + ")"
                                               : std::string()))
                               .c_str());
  if (!state.release.title.empty() && state.release.title != state.release.version &&
      state.release.title != "v" + state.release.version) {
    ImGui::TextWrapped("%s", state.release.title.c_str());
  }
  if (!state.release.notes.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.78f, 0.82f, 0.90f, 1.0f));
    ImGui::TextWrapped("%s", state.release.notes.c_str());
    ImGui::PopStyleColor();
  }
}

void DrawOffer(State& state, SDL_Window*) {
  Title(L("Actualización disponible", "Update available").c_str(), state.scale);
  ImGui::Separator();
  DrawUpdateInfo(state);
  ImGui::Spacing();
  if (Button(L("Actualizar ahora", "Update now"))) {
    StartUpdater(state, state.game_pid, state.game_pid ? "game" : "launcher");
    state.exit_code = kUpdateAccepted;
    state.quit = true;
  }
  if (!state.focus_set) {
    ImGui::FocusItem();  // Ready for Enter or the A button of a gamepad.
    state.focus_set = true;
  }
  ImGui::SameLine();
  if (Button(L("Más tarde", "Later")) || ImGui::IsKeyPressed(ImGuiKey_Escape) ||
      ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight)) {
    state.exit_code = 0;
    state.quit = true;
  }
}

void DrawUpdating(State& state) {
  Title(L("Actualizando", "Updating").c_str(), state.scale);
  ImGui::Separator();
  ProgressBlock(state.update);
  if (state.update.failed) {
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s", state.update.Error().c_str());
    if (Button(L("Cerrar", "Close"))) state.quit = true;
  } else if (state.update.finished) {
    state.quit = true;
  }
}

void DrawMain(State& state, SDL_Window* window) {
  Title("Dragon Ball: Raging Blast", state.scale);
  ImGui::TextDisabled("%s", (L("Port para PC · ", "PC port · ") +
                             (state.has_version ? L("versión ", "version ") + state.version.version
                                                : L("versión de desarrollo", "development build")))
                                .c_str());
  ImGui::Separator();

  const bool busy = state.install.running;
  if (state.installed) {
    ImGui::TextColored(ImVec4(0.45f, 0.90f, 0.50f, 1.0f), "%s",
                       L("Datos del juego instalados.", "Game data installed.").c_str());
  } else {
    ImGui::TextWrapped("%s", L("Elige tu imagen ISO de Dragon Ball: Raging Blast (Europa) de Xbox "
                               "360. Se prepara una sola vez; hacen falta unos 3,5 GB libres.",
                               "Choose your ISO image of Dragon Ball: Raging Blast (Europe) for "
                               "Xbox 360. It's prepared once; about 3.5 GB of free space are needed.")
                                 .c_str());
  }
  ImGui::Spacing();

  const bool use_found = !state.installed && !state.found_iso.empty();
  const std::string found_name = use_found ? ToUtf8(FromUtf8(state.found_iso).filename()) : "";
  if (use_found) {
    ImGui::TextWrapped("%s", (L("Encontrada: ", "Found: ") + found_name).c_str());
  }
  if (Button(state.installed ? L("Jugar", "Play")
             : use_found     ? L("Instalar desde esta ISO", "Install from this ISO")
                             : L("Elegir ISO...", "Choose ISO..."),
             !busy)) {
    if (use_found) {
      StartInstall(state, state.found_iso);
    } else if (state.installed) {
      Start(GameCommand(ExeDir()));
      state.quit = true;
    } else {
      static const SDL_DialogFileFilter filters[] = {{"ISO", "iso"}};
      SDL_ShowOpenFileDialog(OnFileChosen, &state, window, filters, 1, nullptr, false);
    }
  }
  if (!state.focus_set && !busy) {
    ImGui::FocusItem();  // Ready for Enter or the A button of a gamepad.
    state.focus_set = true;
  }
  if (state.installed || use_found) {
    ImGui::SameLine();
    if (Button(state.installed ? L("Reinstalar desde ISO...", "Reinstall from ISO...")
                               : L("Elegir otra ISO...", "Choose another ISO..."),
               !busy)) {
      static const SDL_DialogFileFilter filters[] = {{"ISO", "iso"}};
      SDL_ShowOpenFileDialog(OnFileChosen, &state, window, filters, 1, nullptr, false);
    }
  }
  if (state.has_version) {
    ImGui::SameLine();
    if (Button(L("Buscar actualizaciones", "Check for updates"), !busy && state.check != 1)) {
      if (state.check_thread.joinable()) state.check_thread.join();
      state.check = 1;
      state.check_thread = std::thread([&state] {
        Release release;
        std::string error;
        const bool found = FindUpdate(state.version, release, error);
        state.release = release;
        state.check_error = error;
        state.check = found ? 2 : error.empty() ? 3 : 4;
      });
    }
  }
  if (!state.installed) {
    ImGui::TextDisabled("%s", L("También puedes arrastrar la ISO a esta ventana.",
                                "You can also drop the ISO on this window.")
                                  .c_str());
  }

  ImGui::Spacing();
  if (busy || state.install.failed) ProgressBlock(state.install);
  if (state.install.failed) {
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s", state.install.Error().c_str());
  }
  if (!state.message.empty()) {
    ImGui::TextColored(state.message_is_error ? ImVec4(1.0f, 0.45f, 0.40f, 1.0f)
                                              : ImVec4(0.80f, 0.85f, 0.95f, 1.0f),
                       "%s", state.message.c_str());
  }

  const int check = state.check;
  if (check == 1) {
    ImGui::TextDisabled("%s", L("Buscando actualizaciones...", "Checking for updates...").c_str());
  } else if (check == 3) {
    ImGui::TextDisabled("%s", L("Tienes la última versión.", "You have the latest version.").c_str());
  } else if (check == 4) {
    ImGui::TextDisabled("%s", state.check_error.c_str());
  } else if (check == 2) {
    ImGui::Separator();
    DrawUpdateInfo(state);
    if (Button(L("Actualizar ahora", "Update now"), !busy)) {
      StartUpdater(state, CurrentPid(), "launcher");
      state.quit = true;
    }
  }

#if !defined(_WIN32)
  ImGui::Spacing();
  ImGui::TextDisabled("%s", L("SteamOS: añade rb1.sh a Steam como juego que no es de Steam (ver LEEME).",
                              "SteamOS: add rb1.sh to Steam as a non-Steam game (see the README).")
                                .c_str());
#endif
}

// SDL couldn't start: says why (also on the standard error, for scripts).
int StartFailed(const char* what) {
  const std::string text = std::string(what) + ": " + SDL_GetError();
  std::fprintf(stderr, "rb1-launcher: %s\n", text.c_str());
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Dragon Ball: Raging Blast", text.c_str(), nullptr);
  SDL_Quit();
  return 1;
}

std::string Argument(int argc, char** argv, const char* name) {
  for (int i = 1; i + 1 < argc; ++i) {
    if (std::string(argv[i]) == name) return argv[i + 1];
  }
  return {};
}

bool Flag(int argc, char** argv, const char* name) {
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == name) return true;
  }
  return false;
}

}  // namespace

int main(int argc, char** argv) {
  State state;
  SetSpanish(DetectSpanish());
  state.has_version = ReadVersionInfo(ExeDir(), state.version);
  state.game_pid = std::atoll(Argument(argc, argv, "--game-pid").c_str());

  if (Flag(argc, argv, "--check-update")) {
    CleanOldFiles(ExeDir());  // What the last update couldn't replace while it was running.
    std::string error;
    if (!state.has_version || !FindUpdate(state.version, state.release, error)) {
      SDL_Quit();
      return 0;
    }
    state.mode = Mode::kOffer;
  } else if (Flag(argc, argv, "--update")) {
    state.mode = Mode::kUpdate;
    state.request.url = Argument(argc, argv, "--url");
    state.request.name = Argument(argc, argv, "--name");
    state.request.version = Argument(argc, argv, "--version");
    state.request.size = std::strtoull(Argument(argc, argv, "--size").c_str(), nullptr, 10);
    state.request.wait_pid = std::atoll(Argument(argc, argv, "--wait-pid").c_str());
    state.request.then = Argument(argc, argv, "--then");
    if (state.request.url.empty() || state.request.name.empty()) {
      SDL_Quit();
      return 1;
    }
  } else {
    CleanOldFiles(ExeDir());
    state.installed = GameInstalled(ExeDir());
    if (!state.installed) state.found_iso = FindIso();
    for (int i = 1; i < argc; ++i) {
      if (argv[i][0] != '-') state.chosen = argv[i];
    }
  }

  // SDL starts only now: when the game asks and there's no update, it goes on at once.
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return StartFailed("SDL_Init");
  state.scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
  if (state.scale <= 0.0f) state.scale = 1.0f;
  const int width = int((state.mode == Mode::kMain ? 760 : 620) * state.scale);
  const int height = int((state.mode == Mode::kMain ? 470 : 260) * state.scale);
  SDL_WindowFlags flags = SDL_WINDOW_HIDDEN;
  if (state.mode != Mode::kMain) flags |= SDL_WINDOW_ALWAYS_ON_TOP;
  const std::string title = state.mode == Mode::kOffer ? L("Dragon Ball: Raging Blast - Actualización",
                                                           "Dragon Ball: Raging Blast - Update")
                                                       : std::string("Dragon Ball: Raging Blast");
  SDL_Window* window = SDL_CreateWindow(title.c_str(), width, height, flags);
  if (!window) return StartFailed("SDL_CreateWindow");
  SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
  SDL_ShowWindow(window);
  SDL_RaiseWindow(window);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
  io.ConfigNavCursorVisibleAlways = true;
  SetStyle(state.scale);
  LoadFonts(state.scale);
  ImGui_ImplSDL3_InitForOther(window);
  InitSoftRendererBackend();
  SoftRenderer renderer(window);

  std::thread update_thread;
  if (state.mode == Mode::kUpdate) {
    update_thread = std::thread([&state] { RunUpdate(state.request, state.update); });
  }

  while (!state.quit) {
    // Drawn on the CPU: a frame when something happens, or about 30 per second.
    SDL_WaitEventTimeout(nullptr, 33);
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      ImGui_ImplSDL3_ProcessEvent(&event);
      if (event.type == SDL_EVENT_QUIT) {
        // An update or an installation in progress can't be left half done.
        if ((state.mode != Mode::kUpdate || state.update.finished || state.update.failed) &&
            !state.install.running) {
          state.quit = true;
        }
      } else if (event.type == SDL_EVENT_DROP_FILE && event.drop.data && state.mode == Mode::kMain) {
        std::lock_guard<std::mutex> lock(state.chosen_mutex);
        state.chosen = event.drop.data;
      }
    }
    if (state.mode == Mode::kMain) {
      std::string chosen;
      {
        std::lock_guard<std::mutex> lock(state.chosen_mutex);
        chosen.swap(state.chosen);
      }
      if (!chosen.empty()) StartInstall(state, chosen);
      if (state.install.finished && !state.installed) {
        state.installed = GameInstalled(ExeDir());
        state.message = L("Listo. Ya puedes jugar.", "Done. You can play now.");
        state.message_is_error = false;
        state.focus_set = false;
      }
    }
    if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) {
      SDL_Delay(50);
      continue;
    }

    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::Begin("##launcher", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    switch (state.mode) {
      case Mode::kMain: DrawMain(state, window); break;
      case Mode::kOffer: DrawOffer(state, window); break;
      case Mode::kUpdate: DrawUpdating(state); break;
    }
    ImGui::End();
    ImGui::Render();
    renderer.Render(ImGui::GetDrawData(), 0x121724);
  }

  if (update_thread.joinable()) update_thread.join();
  if (state.mode == Mode::kUpdate && state.update.failed) {
    // The game (or the launcher) opens again as it was, without the update.
    if (state.request.then == "game") {
      Start(GameCommand(ExeDir()));
    } else if (state.request.then == "launcher") {
      Start({ToUtf8(ExePath())});
    }
  }
  if (state.worker.joinable()) state.worker.join();
  if (state.check_thread.joinable()) state.check_thread.join();
  ShutdownSoftRendererBackend();
  ImGui_ImplSDL3_Shutdown();
  ImGui::DestroyContext();
  SDL_DestroyWindow(window);
  SDL_Quit();
  return state.exit_code;
}
