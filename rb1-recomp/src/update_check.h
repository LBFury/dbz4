#pragma once

namespace rb1 {

// In a release (version.json next to the game): without the files of the game, opens
// rb1-launcher to prepare them from the ISO and closes. With them, asks rb1-launcher whether
// there is a newer version on GitHub; it shows the notice and, if the user wants to update, the
// game closes so that the launcher replaces its files and opens it again.
void OfferUpdateBeforeStart();

}  // namespace rb1
