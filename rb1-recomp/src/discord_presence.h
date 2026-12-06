#pragma once

namespace rb1 {

// Shows the game in the activity of Discord ("Playing <name of the Discord application>") while it
// runs, through the local connection of the Discord client (Rich Presence). The application is the
// one set by the discord_app_id cvar; empty disables it. Without Discord running it retries later.
void StartDiscordPresence();

}  // namespace rb1
