#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace rb1 {

// Whether a file of the game may have texts naming Xbox LIVE.
bool MayNameXboxLive(std::string_view file_name);

// The file with "Xbox LIVE" in its texts replaced with the name of the service used for online play
// (Steam), in the same size, with zeros after the end. Empty if the file doesn't name Xbox LIVE or
// can't be changed. Takes the containers of the game: STPZ, STPK and texts of UTF-16.
std::vector<uint8_t> ReplaceXboxLive(const std::vector<uint8_t>& file);

}  // namespace rb1
