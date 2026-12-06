// Draws Dear ImGui on the CPU into the window's surface. The SDL of the SDK is built without its
// renderer, and this way the launcher needs no graphics driver at all (also over remote desktop).
#pragma once

#include <cstdint>
#include <vector>

struct ImDrawData;
struct SDL_Window;

namespace launcher {

class SoftRenderer {
 public:
  explicit SoftRenderer(SDL_Window* window);
  // Draws the frame over the background color (0xRRGGBB) and shows it.
  void Render(ImDrawData* data, uint32_t background);

 private:
  SDL_Window* window_;
  std::vector<uint32_t> pixels_;  // 0x00RRGGBB
  int width_ = 0;
  int height_ = 0;
};

// Sets the flags of the backend in ImGuiIO (after ImGui::CreateContext), and clears them and the
// textures (before ImGui::DestroyContext).
void InitSoftRendererBackend();
void ShutdownSoftRendererBackend();

}  // namespace launcher
