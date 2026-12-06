#pragma once

#include <filesystem>

namespace rex {
class Runtime;
}

namespace rb1 {

// Replaces the icons of the buttons of the controller drawn by the game (`dbz_font_pad`), and adds
// the "Buttons" setting for choosing them to the game's own Options > Controls screen.
//
// The icons of every style are DXT5 DDS files in <executable>/buttons/<style>, named like the
// textures of the game (only the number in the beginning of the name is important). Textures of
// other packs can be replaced too, see the list in the source, with DDS files named exactly like
// them in <executable>/buttons/<style>/<pack>. The textures that a style doesn't have are displayed
// with the original ones.
void InitializeButtonIcons(rex::Runtime& runtime, const std::filesystem::path& game_root,
                           const std::filesystem::path& executable_dir,
                           const std::filesystem::path& user_data_dir);

}  // namespace rb1
