#include "soft_renderer.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "imgui.h"

namespace launcher {

namespace {

struct Texture {
  const unsigned char* pixels = nullptr;
  int width = 0;
  int height = 0;
  int bytes_per_pixel = 4;
};

struct Clip {
  int x0, y0, x1, y1;
};

// Position in pixels of the surface; texture coordinates; color as IM_COL32 (0xAABBGGRR).
struct Vertex {
  float x, y, u, v;
  uint32_t color;
};

// One side of a triangle, from u to v. At() is positive inside the triangle.
struct Edge {
  float ux, uy, dx, dy;
  bool includes_ties;  // Whether points exactly on it are drawn (once for two triangles).
  Edge(const Vertex& u, const Vertex& v)
      : ux(u.x), uy(u.y), dx(v.x - u.x), dy(v.y - u.y), includes_ties(dy > 0 || (dy == 0 && dx > 0)) {}
  float At(float px, float py) const { return dx * (py - uy) - dy * (px - ux); }
  bool Inside(float w) const { return w > 0 || (w == 0 && includes_ties); }
};

float Orient(const Vertex& a, const Vertex& b, const Vertex& c) {
  return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

uint32_t Sample(const Texture& texture, float u, float v) {
  if (!texture.pixels) return 0xFFFFFFFFu;
  const int x = std::clamp(int(u * float(texture.width)), 0, texture.width - 1);
  const int y = std::clamp(int(v * float(texture.height)), 0, texture.height - 1);
  const unsigned char* p =
      texture.pixels + (size_t(y) * size_t(texture.width) + size_t(x)) * size_t(texture.bytes_per_pixel);
  if (texture.bytes_per_pixel == 1) return (uint32_t(p[0]) << 24) | 0x00FFFFFFu;
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

uint32_t Modulate(uint32_t a, uint32_t b) {
  uint32_t result = 0;
  for (int shift = 0; shift < 32; shift += 8) {
    const uint32_t x = (a >> shift) & 0xFF;
    const uint32_t y = (b >> shift) & 0xFF;
    result |= ((x * y + 127) / 255) << shift;
  }
  return result;
}

uint32_t Mix(uint32_t a, uint32_t b, uint32_t c, float wa, float wb, float wc) {
  uint32_t result = 0;
  for (int shift = 0; shift < 32; shift += 8) {
    const float value = float((a >> shift) & 0xFF) * wa + float((b >> shift) & 0xFF) * wb +
                        float((c >> shift) & 0xFF) * wc;
    result |= uint32_t(std::clamp(int(value + 0.5f), 0, 255)) << shift;
  }
  return result;
}

// Blends a color (IM_COL32) over a pixel (0x00RRGGBB).
void Blend(uint32_t& pixel, uint32_t color) {
  const uint32_t alpha = color >> 24;
  if (alpha == 0) return;
  const uint32_t r = color & 0xFF, g = (color >> 8) & 0xFF, b = (color >> 16) & 0xFF;
  if (alpha == 255) {
    pixel = (r << 16) | (g << 8) | b;
    return;
  }
  const uint32_t rest = 255 - alpha;
  const uint32_t pr = (pixel >> 16) & 0xFF, pg = (pixel >> 8) & 0xFF, pb = pixel & 0xFF;
  pixel = (((r * alpha + pr * rest + 127) / 255) << 16) | (((g * alpha + pg * rest + 127) / 255) << 8) |
          ((b * alpha + pb * rest + 127) / 255);
}

void DrawTriangle(uint32_t* pixels, int width, const Clip& clip, Vertex a, Vertex b, Vertex c,
                  const Texture& texture) {
  float area = Orient(a, b, c);
  if (std::fabs(area) < 1e-6f) return;
  if (area < 0) {
    std::swap(b, c);
    area = -area;
  }
  const int x0 = std::max(clip.x0, int(std::floor(std::min({a.x, b.x, c.x}))));
  const int x1 = std::min(clip.x1, int(std::ceil(std::max({a.x, b.x, c.x}))));
  const int y0 = std::max(clip.y0, int(std::floor(std::min({a.y, b.y, c.y}))));
  const int y1 = std::min(clip.y1, int(std::ceil(std::max({a.y, b.y, c.y}))));
  if (x0 >= x1 || y0 >= y1) return;

  const bool same_color = a.color == b.color && b.color == c.color;
  const bool same_uv = a.u == b.u && b.u == c.u && a.v == b.v && b.v == c.v;
  const uint32_t flat = Modulate(a.color, Sample(texture, a.u, a.v));
  const Edge e0(b, c), e1(c, a), e2(a, b);  // Opposite to a, b and c.
  const float inverse = 1.0f / area;
  for (int y = y0; y < y1; ++y) {
    const float py = float(y) + 0.5f;
    uint32_t* row = pixels + size_t(y) * size_t(width);
    for (int x = x0; x < x1; ++x) {
      const float px = float(x) + 0.5f;
      const float w0 = e0.At(px, py), w1 = e1.At(px, py), w2 = e2.At(px, py);
      if (!e0.Inside(w0) || !e1.Inside(w1) || !e2.Inside(w2)) continue;
      uint32_t color = flat;
      if (!same_color || !same_uv) {
        const float l0 = w0 * inverse, l1 = w1 * inverse, l2 = 1.0f - l0 - l1;
        const uint32_t vertex = same_color ? a.color : Mix(a.color, b.color, c.color, l0, l1, l2);
        const uint32_t texel =
            same_uv ? Sample(texture, a.u, a.v)
                    : Sample(texture, a.u * l0 + b.u * l1 + c.u * l2, a.v * l0 + b.v * l1 + c.v * l2);
        color = Modulate(vertex, texel);
      }
      Blend(row[x], color);
    }
  }
}

Texture TextureOf(ImTextureID id) {
  Texture texture;
  if (id == ImTextureID_Invalid || id == 0) return texture;
  const ImTextureData* data = reinterpret_cast<const ImTextureData*>(uintptr_t(id));
  texture.pixels = data->Pixels;
  texture.width = data->Width;
  texture.height = data->Height;
  texture.bytes_per_pixel = data->BytesPerPixel;
  return texture;
}

// The textures of ImGui are read directly from its own pixels: nothing to upload.
void UpdateTextures(ImDrawData* data) {
  if (!data->Textures) return;
  for (ImTextureData* texture : *data->Textures) {
    if (texture->Status == ImTextureStatus_WantCreate) {
      texture->SetTexID(ImTextureID(reinterpret_cast<uintptr_t>(texture)));
      texture->SetStatus(ImTextureStatus_OK);
    } else if (texture->Status == ImTextureStatus_WantUpdates) {
      texture->SetStatus(ImTextureStatus_OK);
    } else if (texture->Status == ImTextureStatus_WantDestroy && texture->UnusedFrames > 0) {
      texture->SetTexID(ImTextureID_Invalid);
      texture->SetStatus(ImTextureStatus_Destroyed);
    }
  }
}

}  // namespace

void InitSoftRendererBackend() {
  ImGuiIO& io = ImGui::GetIO();
  io.BackendRendererName = "rb1_soft_renderer";
  io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures;
}

void ShutdownSoftRendererBackend() {
  for (ImTextureData* texture : ImGui::GetPlatformIO().Textures) {
    if (texture->RefCount == 1) {
      texture->SetTexID(ImTextureID_Invalid);
      texture->SetStatus(ImTextureStatus_Destroyed);
    }
  }
  ImGuiIO& io = ImGui::GetIO();
  io.BackendRendererName = nullptr;
  io.BackendFlags &= ~(ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures);
}

SoftRenderer::SoftRenderer(SDL_Window* window) : window_(window) {}

void SoftRenderer::Render(ImDrawData* data, uint32_t background) {
  UpdateTextures(data);
  SDL_Surface* surface = SDL_GetWindowSurface(window_);
  if (!surface || surface->w <= 0 || surface->h <= 0) return;
  if (surface->w != width_ || surface->h != height_) {
    width_ = surface->w;
    height_ = surface->h;
    pixels_.resize(size_t(width_) * size_t(height_));
  }
  std::fill(pixels_.begin(), pixels_.end(), background);

  const ImVec2 origin = data->DisplayPos;
  const float sx = data->DisplaySize.x > 0 ? float(width_) / data->DisplaySize.x : 1.0f;
  const float sy = data->DisplaySize.y > 0 ? float(height_) / data->DisplaySize.y : 1.0f;
  for (const ImDrawList* list : data->CmdLists) {
    const ImDrawVert* vertices = list->VtxBuffer.Data;
    const ImDrawIdx* indices = list->IdxBuffer.Data;
    for (const ImDrawCmd& command : list->CmdBuffer) {
      if (command.UserCallback) {
        if (command.UserCallback != ImDrawCallback_ResetRenderState) command.UserCallback(list, &command);
        continue;
      }
      const Clip clip = {std::max(0, int(std::floor((command.ClipRect.x - origin.x) * sx))),
                         std::max(0, int(std::floor((command.ClipRect.y - origin.y) * sy))),
                         std::min(width_, int(std::ceil((command.ClipRect.z - origin.x) * sx))),
                         std::min(height_, int(std::ceil((command.ClipRect.w - origin.y) * sy)))};
      if (clip.x0 >= clip.x1 || clip.y0 >= clip.y1) continue;
      const Texture texture = TextureOf(command.GetTexID());
      for (unsigned int i = 0; i + 2 < command.ElemCount; i += 3) {
        Vertex triangle[3];
        for (int k = 0; k < 3; ++k) {
          const ImDrawVert& vertex = vertices[command.VtxOffset + indices[command.IdxOffset + i + k]];
          triangle[k] = {(vertex.pos.x - origin.x) * sx, (vertex.pos.y - origin.y) * sy, vertex.uv.x,
                         vertex.uv.y, vertex.col};
        }
        DrawTriangle(pixels_.data(), width_, clip, triangle[0], triangle[1], triangle[2], texture);
      }
    }
  }

  SDL_Surface* frame =
      SDL_CreateSurfaceFrom(width_, height_, SDL_PIXELFORMAT_XRGB8888, pixels_.data(), width_ * 4);
  if (frame) {
    SDL_BlitSurface(frame, nullptr, surface, nullptr);
    SDL_DestroySurface(frame);
  }
  SDL_UpdateWindowSurface(window_);
}

}  // namespace launcher
