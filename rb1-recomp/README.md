# Dragon Ball: Raging Blast — ReXGlue Windows port

This project targets the European Xbox 360 release. It does not redistribute
the game, an ISO or decryption keys: `rb1-launcher` (in `launcher/`) prepares
`assets/` from the player's own ISO. Use only a copy that you are entitled to
use. The build runs with the four AFS packages represented as directories.

## Resource layout

`tools/prepare_local_assets.ps1` extracts the four packages to:

```
assets/
  default.xex
  data/X360/
    boot/       # boot AFS payloads, including logos and loading assets
    game/       # characters, maps, techniques and story assets
    progress/   # menus and related UI assets
    sound/      # ADX voice assets
```

Each directory contains the original files plus `.afs-header.bin` and two small
manifests. `VirtualAfs` is mounted directly in ReXGlue's `game:`/`d:` VFS and
reconstructs the AFS byte stream on read, so the final install does not require
the original four `.afs` files. `tools/extract_afs.py verify --directory <pack>`
validates file sizes and hashes.

## Initial setup

The simplest way: build only the `rb1-launcher` target (it doesn't need the
game), copy it with its `afl/` folder into `rb1-recomp/` and open your ISO with
it (`rb1-launcher image.iso`): it writes `assets/` next to itself, where code
generation looks for `default.xex`. Or, from the workspace root, use the
already extracted Xbox 360 files and AFL lists:

```powershell
./rb1-recomp/tools/prepare_local_assets.ps1 `
  -ExtractedGame './Dragon Ball - Raging Blast (Europe)' `
  -AflDirectory './Source Materials/AFL'
```

The workspace keeps its build tools on `G:` (no space is required on `C:`):

```
tools/portable/cmake-4.3.3/
tools/portable/ninja/
tools/portable/llvm-mingw-20260826/
```

With the local assets already prepared, configure and build with:

```powershell
$cmake = './tools/portable/cmake-4.3.3/cmake-4.3.3-windows-x86_64/bin/cmake.exe'
& $cmake --build ./rb1-recomp/out/portable-debug-rex010-proc --target rb1 --parallel 4
```

The executable is written to
`rb1-recomp/out/portable-debug-rex010-proc/rb1.exe`. Keep these files beside
it when distributing the local build: `librexruntimed.dll`, `libc++.dll`,
`libunwind.dll`, and `libwinpthread-1.dll`. The CMake post-build step copies
the LLVM-MinGW runtime DLLs automatically.

The checked configuration records only branch targets discovered from this RB1
XEX itself, so code generation completes without unresolved-call fallbacks.
Do not copy RB2 addresses into `config/rb1_codegen.toml`: its executable layout
is different. The directory-backed AFS device sits below the standard
`NtCreateFile`/`NtReadFile` implementation and preserves normal host access for
every non-AFS path. On MinGW, `src/runtime_import_shims.cpp` bridges ReXGlue's
Xbox `__imp__` naming convention to the exported runtime entry points.

## Reference sources

- ReXGlue provides the static recompilation runtime/toolkit.
- WistfulHopes/RB2 informs the broad runtime/heap/file-hook architecture only.
- adsl14/Raging-tools and ascomods/game-assets-converter remain in `thirdparty/`
  for inspecting and converting individual game assets.
