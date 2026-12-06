# dbz4 — Dragon Ball: Raging Blast Static Recompilation

**A native recompilation project for Windows, Linux and SteamOS, based on the European Xbox 360 release of Dragon Ball: Raging Blast.**

[![Windows](https://img.shields.io/badge/Platform-Windows-0078D4)](#supported-platforms)
[![Linux](https://img.shields.io/badge/Platform-Linux-FCC624)](#supported-platforms)
[![SteamOS](https://img.shields.io/badge/Platform-SteamOS-1B2838)](#supported-platforms)
[![Steamworks](https://img.shields.io/badge/Steamworks%20SDK-1.65-171A21)](#online-multiplayer)
[![YouTube](https://img.shields.io/badge/YouTube-Fury916-FF0000)](https://www.youtube.com/@lbfury916)

## Overview

**dbz4** is an independent fan-made project focused on the static recompilation of the European Xbox 360 version of **Dragon Ball: Raging Blast (2009)**, with the goal of bringing the original game to modern desktop and handheld gaming platforms.

The project aims to enable the original game code to run natively on Windows, Linux and SteamOS, without relying on a conventional Xbox 360 emulator. Through static recompilation, the original PowerPC instructions are translated into code suitable for execution on the host system, while the platform-specific functionality required by the game is adapted to modern environments.

The objective is to preserve the original gameplay experience, including its combat mechanics, animations, physics, visual identity and overall presentation, while making the game more accessible on contemporary hardware.

A particular emphasis is placed on performance, portability and online connectivity. Rather than exclusively targeting high-end gaming PCs, dbz4 is designed with low-end and mid-range devices in mind by modern computing standards.

## Key features and objectives

- Static recompilation of the European Xbox 360 release of Dragon Ball: Raging Blast.
- Native execution on Windows, Linux and SteamOS as the target platforms.
- A focus on efficiency and accessibility for modest hardware configurations.
- Preservation of the original game's mechanics and visual identity.
- Online multiplayer integration using Steamworks SDK 1.65.
- Steam-based player identification and in-game display names.
- Support for multiplayer invitations through Steam.
- Selectable PlayStation 3 and SteamOS button prompts directly from the in-game Options menu.
- A foundation for ongoing technical improvements, portability and game preservation.

## Supported platforms

| Platform | Target support |
| --- | --- |
| Windows | Native execution |
| Linux | Native execution |
| SteamOS | Native execution |
| Steam Deck | Targeted compatibility |

Windows, Linux and SteamOS are the project's primary target platforms. Portable gaming devices such as the Steam Deck are also an important part of its accessibility goals.

Compatibility and performance may vary depending on the device, operating system and development progress.

## Performance and accessibility

One of the main priorities of dbz4 is to make Dragon Ball: Raging Blast accessible to players who do not necessarily own a modern high-end gaming PC.

Traditional console emulation requires the host system to reproduce the behavior of the original hardware, which can introduce additional computational overhead. Static recompilation offers an alternative approach by translating the original game code ahead of time, with the aim of reducing the overhead associated with real-time CPU instruction translation.

The project is therefore intended for a broad range of devices, including:

- Low-end and mid-range desktop computers.
- Older gaming PCs.
- Entry-level gaming laptops.
- Handheld gaming PCs running SteamOS or Linux.

The goal is to deliver a stable, responsive and efficient experience while maintaining the original feel of the game. Specific minimum hardware requirements and performance expectations will depend on testing and optimization; no particular frame rate or hardware configuration is guaranteed at this stage.

## Online multiplayer

### Steamworks SDK 1.65

Online multiplayer in dbz4 is powered by **Steamworks SDK 1.65**, allowing the game to connect to Steam and make use of its social and multiplayer infrastructure instead of depending on the original Xbox Live services.

The Steam integration allows players to:

- Connect using their Steam accounts.
- Invite Steam friends to multiplayer sessions through Steam's invitation system.
- Receive and join multiplayer invitations.
- Use their Steam profile name as their in-game player name.

### Steam player identity

The name displayed in-game is the player's **Steam profile display name**. This provides a consistent identity across online sessions and allows players to recognize their friends using the names they are already familiar with on Steam.

Steam must be running and the player must be signed into a Steam account to use Steam-dependent online features.

Steam integration does not imply that dbz4 is officially published on the Steam Store or affiliated with Valve.

## Customizable controller button prompts

To provide a more familiar and platform-consistent experience, dbz4 includes additional selectable controller button layouts directly within the original in-game **Options** menu.

Alongside the original Xbox 360 presentation, players can select alternative button prompts suited to their preferred controllers or gaming devices:

| Button layout | Description |
| --- | --- |
| Xbox 360 | Original Xbox 360-style button icons. |
| PlayStation 3 | DualShock 3-style icons, including Cross, Circle, Square and Triangle, inspired by the PlayStation 3 version of the game. |
| SteamOS | Steam Deck-style button icons and controller illustration, designed for a more consistent experience on SteamOS-powered handheld devices. |

The layout can be changed directly from the Options menu, without manually editing configuration files or replacing assets. The selected style is used for the corresponding control diagrams and button prompts, including menu navigation.

![Comparison of PlayStation 3 and SteamOS controller button layouts](controls.jpg)

*PlayStation 3 button layout (left) and SteamOS button layout (right).*

## Original game requirements

**dbz4 requires a legally obtained personal copy of Dragon Ball: Raging Blast for Xbox 360 (European version).**

| | Required game |
| --- | --- |
| Title | Dragon Ball: Raging Blast |
| Original platform | Xbox 360 |
| Region | Europe (PAL) |
| Original release | 2009 |
| Developer | Spike |
| Publisher | Namco Bandai Games |

Only the European Xbox 360 version is targeted by this project. Compatibility with other regional Xbox 360 releases or the PlayStation 3 version is not guaranteed.

The project is not a standalone distribution of the original game. Users must provide the necessary game data from their own legally obtained copy. The repository is not intended to distribute the original game, its copyrighted assets, or unauthorized copies of the game files.

## Download and installation

1. Open the [Releases](https://github.com/LBFury/dbz4/releases) page and download the package for your system:

   | System | Package |
   | --- | --- |
   | Windows 10/11 (64-bit) | `RB1-Windows-vX.Y.Z.zip` |
   | Linux (64-bit) | `RB1-Linux-vX.Y.Z.tar.gz` |
   | SteamOS / Steam Deck | `RB1-SteamOS-vX.Y.Z.tar.gz` |

2. Extract it to a folder with about 4 GB of free space (on Linux, to a Linux file system such as ext4 or btrfs).
3. Open **rb1-launcher** and choose your ISO image of the European Xbox 360 version (or drop it on the window). The launcher checks that it is the right game and prepares the game files from it in about a minute. An ISO left next to the game or in the Downloads folder is offered automatically, which also works in the game mode of the Steam Deck.
4. Press **Play**. From then on the game can be opened directly (`rb1.exe` on Windows, `rb1.sh` on Linux and SteamOS). The ISO is no longer needed.

Each package includes a `LEEME.txt` file (Spanish and English) with the details for its system, such as adding `rb1.sh` to Steam as a non-Steam game on the Steam Deck.

| System | Requirements |
| --- | --- |
| Windows | 64-bit Windows 10 or 11, a graphics card with Direct3D 12. |
| Linux / SteamOS | 64-bit, glibc 2.31 or later, Vulkan 1.1, a CPU with AVX2. |

## Updates

When the game opens, it asks GitHub for the latest release of this repository. If there is a newer version, a small window shows the version and a short summary of the changes, with **Update now** and **Later**. Updating closes the game, downloads the package for the same system, replaces the program files and opens the game again. The game files (`assets`), saves and options (`userdata`) and `rb1.toml` are kept.

The check can be turned off with `check_for_updates = false` in `rb1.toml`.

## What is static recompilation?

Static recompilation is a technique that translates machine instructions from an original target architecture into code that can run on a different architecture ahead of execution.

In the case of dbz4, this approach is used to adapt the original Xbox 360 PowerPC game code to modern host systems. The project also involves adapting the platform-specific services required by the game, including graphics, audio, input, memory management and networking.

The aim is not to recreate the game from scratch, but to preserve its original code and behavior while making it executable in a modern environment.

### What dbz4 is — and what it is not

- **It is** a static recompilation project based on the European Xbox 360 version of Dragon Ball: Raging Blast.
- **It is** a project focused on technical preservation, accessibility and native execution.
- **It is not** a general-purpose Xbox 360 emulator.
- **It is not** an official remake, remaster or commercial PC release of the original game.
- **It is not** a replacement for owning the original game.

## Development philosophy

The development of dbz4 is guided by five core principles:

1. **Preservation:** Retain the identity and behavior of the original game as closely as possible.
2. **Performance:** Reduce unnecessary computational overhead and prioritize efficient execution.
3. **Portability:** Bring the game to multiple modern operating systems and device types.
4. **Accessibility:** Make the experience available to users with modest hardware, not just high-end gaming systems.
5. **Connectivity:** Integrate modern online functionality through Steam while maintaining the original multiplayer experience.

## Future development

Potential areas for continued development and technical improvement include:

- Further performance and memory optimizations.
- Improved frame pacing and input responsiveness.
- Expanded controller compatibility.
- Additional graphics configuration options.
- Higher-resolution rendering.
- Steam Deck and SteamOS-specific optimizations.
- Further quality-of-life improvements.
- Improved online stability and additional multiplayer capabilities.
- Extensibility and potential modding support.

These are prospective development goals rather than guarantees of currently available functionality. Their implementation will depend on technical feasibility and the evolution of the project.

## Building from source

```
dbz4/
  patches/rexglue-sdk.patch   changes to ReXGlue SDK used by the port
  rb1-recomp/                 the game project (CMake), the launcher and the release tools
  tools/                      toolchain file for the Linux / SteamOS cross-build
  thirdparty/                 (not in git) the SDK and the code generator
```

1. **SDK.** Clone [rexglue-sdk](https://github.com/rexglue/rexglue-sdk) at commit `f5337cd` into `thirdparty/rexglue-sdk-build`, with its submodules, and apply the patch:

   ```
   git clone https://github.com/rexglue/rexglue-sdk.git thirdparty/rexglue-sdk-build
   cd thirdparty/rexglue-sdk-build
   git checkout f5337cdc947ff6d4c4196737e2c807a48f2a1fc2
   git submodule update --init --recursive
   git apply ../../patches/rexglue-sdk.patch
   ```

2. **Code generator.** Extract the ReXGlue SDK 0.10.0 binaries for Windows into `thirdparty/rexglue-sdk-0.10.0-win-amd64`, so that `win-amd64/bin/rexglue.exe` exists there.
3. **Tools.** LLVM-MinGW 20260826 (UCRT, x86_64), CMake 3.25 or later and Ninja. For Linux and SteamOS, also the sysroot of the Steam Runtime 3 "sniper" SDK. Put them in one folder (`llvm-mingw-20260826/`, `ninja/`, `steamrt-sniper/sysroot/`) and set the `RB1_TOOLS` environment variable to it. Python 3 is used by the pkg-config helper and the release script.
4. **Game files.** Code generation reads `rb1-recomp/assets/default.xex`. Build the `rb1-launcher` target first (it doesn't need the game), copy it with its `afl` folder into `rb1-recomp/`, and open your ISO with it.
5. **Build** from `rb1-recomp/`:

   ```
   cmake --preset win-amd64-release
   cmake --build --preset win-amd64-release
   cmake --preset linux-steamos-release
   cmake --build --preset linux-steamos-release
   ```

6. **Packages.** `python tools/make_release.py --version X.Y.Z` writes the three packages and their SHA-256 sums to `rb1-recomp/out/releases`.

The code generated from the game's executable (`rb1-recomp/generated`) and the game files are never committed.

### Publishing a release

Upload the three packages to a GitHub release tagged `vX.Y.Z` (for example with `gh release create`). The updater looks for assets named `RB1-Windows-vX.Y.Z.zip`, `RB1-Linux-vX.Y.Z.tar.gz` and `RB1-SteamOS-vX.Y.Z.tar.gz`, and the first lines of the release notes are shown in the update window.

The patch modifies ReXGlue SDK, which keeps its own license (see its repository). The Steamworks headers included in the patch belong to Valve.

## Bug reports and contributions

Feedback and reproducible bug reports are welcome through the GitHub Issues section of this repository, where available.

When reporting an issue, please provide as much relevant information as possible, including:

- Your operating system and hardware configuration.
- The version or build of dbz4 you are using.
- The steps required to reproduce the issue.
- Any relevant logs, error messages or screenshots.

Do not attach or redistribute copyrighted game files when submitting bug reports.

## Follow the project

Follow **Fury916** on YouTube for content related to Dragon Ball: Raging Blast, technical experimentation, modding and project developments.

**YouTube:** [youtube.com/@lbfury916](https://www.youtube.com/@lbfury916)

## Disclaimer

**dbz4** is an unofficial, independent, fan-made project developed for educational, technical and video game preservation purposes.

It is not affiliated with, endorsed by, sponsored by or associated with Bandai Namco Entertainment, Spike Chunsoft, Shueisha, Toei Animation, Microsoft, Valve or any other respective rights holder.

Dragon Ball, Dragon Ball: Raging Blast and all associated characters, trademarks, artwork, music and original game content belong to their respective rights holders. Xbox, PlayStation, Steam and SteamOS are trademarks of their respective owners.

A legally obtained personal copy of the European Xbox 360 version of Dragon Ball: Raging Blast is required.

---

**Preserving the original experience. Bringing Raging Blast to modern hardware.**
