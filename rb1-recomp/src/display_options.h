#pragma once

#include <filesystem>

namespace rex {
class Runtime;
}

namespace rb1 {

// Options of the display added to the game's own Options > Screen panel, as pages after its rows:
// output (window, fullscreen at the resolution of the desktop, or an exclusive mode of the
// monitor), refresh rate of the exclusive mode, VSync, anti-aliasing, upscaling (bilinear, AMD CAS,
// AMD FSR 1.0) and the internal resolution. They are cvars of the runtime, saved in
// <user data>/display.cfg once changed in the menu.

// Applies the saved settings to the cvars not given on the command line. Before the setup.
void LoadDisplaySettings(const std::filesystem::path& user_data_dir);

void InitializeDisplayOptions(rex::Runtime& runtime, const std::filesystem::path& user_data_dir);

}  // namespace rb1
