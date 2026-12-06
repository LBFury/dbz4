cmake_minimum_required(VERSION 3.25)
project(rb1_recomp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(RB1_ENABLE_THIN_LTO
    "Enable ThinLTO for the generated RB1 recompiler target (benchmark build)" OFF)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/generated/rexglue.cmake")
    message(FATAL_ERROR
        "Run ReXGlue codegen first so generated/rexglue.cmake is available.\n"
        "See README.md for the one-command setup.")
endif()

# The locally-built MinGW rexglue host tool currently faults while replacing
# compressed generated files on this Windows volume. Use the official 0.10.0
# host binary kept in the project tree for codegen, while continuing to build
# and link the locally-patched SDK runtime. Transform a build-directory copy so
# a later codegen pass may safely refresh generated/rexglue.cmake.
set(RB1_REXGLUE_CODEGEN_EXECUTABLE
    "${CMAKE_CURRENT_SOURCE_DIR}/../thirdparty/rexglue-sdk-0.10.0-win-amd64/win-amd64/bin/rexglue.exe"
    CACHE FILEPATH "ReXGlue host executable used to regenerate RB1 code")
if(NOT EXISTS "${RB1_REXGLUE_CODEGEN_EXECUTABLE}")
    message(FATAL_ERROR "RB1 ReXGlue codegen executable not found: ${RB1_REXGLUE_CODEGEN_EXECUTABLE}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/generated/rexglue.cmake")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/generated/rexglue.cmake" RB1_REXGLUE_CMAKE)
string(REPLACE
    "COMMAND $<TARGET_FILE:rex::rexglue> codegen"
    "COMMAND \"${RB1_REXGLUE_CODEGEN_EXECUTABLE}\" codegen"
    RB1_REXGLUE_CMAKE "${RB1_REXGLUE_CMAKE}")
set(RB1_REXGLUE_CMAKE_COPY "${CMAKE_CURRENT_BINARY_DIR}/rb1_rexglue.cmake")
file(WRITE "${RB1_REXGLUE_CMAKE_COPY}" "${RB1_REXGLUE_CMAKE}")
include("${RB1_REXGLUE_CMAKE_COPY}")

# ReXGlue's vendored FFmpeg configuration is generated for the Microsoft
# CRT.  llvm-mingw uses the UCRT but does not ship MSVC's crtversion.h; the
# only FFmpeg use is a guarded check for legacy MSVC linker pragmas.  Supply
# a no-op compatibility header to the two FFmpeg targets when using MinGW.
if(MINGW)
    set(RB1_MINGW_COMPAT_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mingw-compat")
    foreach(RB1_FFMPEG_TARGET IN ITEMS libavutil libavcodec)
        if(TARGET ${RB1_FFMPEG_TARGET})
            target_include_directories(${RB1_FFMPEG_TARGET} PRIVATE ${RB1_MINGW_COMPAT_INCLUDE})
        endif()
    endforeach()
    foreach(RB1_D3D12_TARGET IN ITEMS rexui rexgpu-xenos)
        if(TARGET ${RB1_D3D12_TARGET})
            target_include_directories(${RB1_D3D12_TARGET} BEFORE PRIVATE ${RB1_MINGW_COMPAT_INCLUDE})
            target_compile_options(${RB1_D3D12_TARGET} PRIVATE -fms-extensions)
        endif()
    endforeach()
    # The MinGW export-definition file also exposes ImGui's global helpers to
    # the host executable. Clang drops inline helpers in an optimised build,
    # so keep this UI-only target unoptimised while the game, kernel and GPU
    # emulation remain built as Release code.
    if(CMAKE_BUILD_TYPE STREQUAL "Release" AND TARGET imgui)
        target_compile_options(imgui PRIVATE -O0)
    endif()
endif()

# libmspack's cabextract shim directory is made of POSIX symbolic links.  On
# Windows checkouts without Developer Mode those links are regular text files,
# so use the real, tracked libmspack source directory instead.
if(CMAKE_HOST_WIN32 AND TARGET mspack)
    set(RB1_MSPACK_REAL_DIR "${REXSDK_DIR}/thirdparty/libmspack/libmspack/mspack")
    if(EXISTS "${RB1_MSPACK_REAL_DIR}/lzxd.c")
        set_property(TARGET mspack PROPERTY SOURCES "${RB1_MSPACK_REAL_DIR}/lzxd.c")
        set_property(TARGET mspack PROPERTY INCLUDE_DIRECTORIES "${RB1_MSPACK_REAL_DIR}")
        set_property(TARGET mspack PROPERTY INTERFACE_INCLUDE_DIRECTORIES "${RB1_MSPACK_REAL_DIR}")
    endif()
endif()

# rexcore uses _mm_shuffle_epi8 in its endian-swapping fast path.  Clang
# requires the corresponding SSSE3 target feature to be explicit.
if(MINGW AND TARGET rexcore AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|x86_64)$")
    target_compile_options(rexcore PRIVATE -mssse3 -fms-extensions)
endif()
if(MINGW AND TARGET rexaudio AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|x86_64)$")
    target_compile_options(rexaudio PRIVATE -mssse3)
endif()
if(MINGW AND TARGET rexgpu-xenos AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|x86_64)$")
    target_compile_options(rexgpu-xenos PRIVATE -mssse3)
endif()

set(RB1_SOURCES
    src/main.cpp
    src/button_icons.cpp
    src/manual_functions.cpp
    src/online_texts.cpp
    src/discord_presence.cpp
    src/display_options.cpp
    src/virtual_afs.cpp
    src/update_check.cpp
)
if(WIN32)
    # ELF builds import the runtime's __imp__ entry points directly.
    list(APPEND RB1_SOURCES src/runtime_import_shims.cpp)
    # Icon of the executable and its window.
    enable_language(RC)
    list(APPEND RB1_SOURCES res/rb1.rc)
endif()

# LLVM-MinGW cannot consume C++ vtable data imported from a DLL reliably: it
# emits a code import thunk for _ZTVN... instead of the vtable address.  The
# SDL context is owned by the host executable, so compile its two small
# implementations locally.  This gives the context a valid in-process vtable
# while the rest of ReXGlue remains provided by librexruntimed.dll.
if(MINGW)
    list(APPEND RB1_SOURCES
        ${REXSDK_DIR}/src/ui/windowed_app_context.cpp
        ${REXSDK_DIR}/src/ui/windowed_app_context_sdl.cpp
    )
endif()

if(WIN32)
    add_executable(rb1 WIN32 ${RB1_SOURCES})
else()
    add_executable(rb1 ${RB1_SOURCES})
endif()

target_include_directories(rb1 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/generated
    ${REXSDK_DIR}/thirdparty/imgui
)
rexglue_setup_target(rb1 GPU_PLUGINS xenos)

# FSR 1.0 and CAS of the presenter: their shaders are prebuilt in the SDK, and they need no
# FidelityFX runtime. The define changes the layout of rex::ui::Presenter, so every target that
# sees that class gets it (not the recompiled game, which doesn't).
foreach(RB1_FFX_TARGET IN ITEMS rexcore rexfilesystem rexinput rexaudio rexui rexruntime
                                rexgpu-xenos rb1)
    if(TARGET ${RB1_FFX_TARGET})
        target_compile_definitions(${RB1_FFX_TARGET} PRIVATE REX_HAS_FIDELITYFX_SDK=1)
    endif()
endforeach()

if(MINGW AND TARGET rb1_recomp)
    # The portable build intentionally keeps the host runtime in its Debug
    # configuration for diagnostics, but the generated PPC code is the hot
    # path for every game frame. Compile just that large AOT target as an
    # optimized binary so diagnostic support does not make menu and battle
    # simulation CPU-bound.
    target_compile_options(rb1_recomp PRIVATE -O3 -DNDEBUG)

    # The packaged 0.10.0 codegen emits SEH_TRY/SEH_CATCH_ALL in generated
    # functions, while the newer source SDK no longer puts their definition in
    # the generated PCH. Force-include the compatibility header for every
    # recompiled translation unit (and its PCH) under LLVM-MinGW.
    target_compile_options(rb1_recomp PRIVATE
        -fms-extensions
        -include rex/platform/exceptions.h
    )

    # Keep this opt-in while it is benchmarked. ThinLTO gives LLVM visibility
    # across the generated AOT translation units without changing the guest
    # instruction stream or requiring a newer CPU feature level.
    if(RB1_ENABLE_THIN_LTO)
        target_compile_options(rb1_recomp PRIVATE -flto=thin)
        target_link_options(rb1 PRIVATE -flto=thin)
    endif()
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND TARGET rb1_recomp)
    # SteamOS build. See the MinGW section above for the reasons of the include.
    # Contraction would change the results of guest floating-point arithmetic.
    target_compile_options(rb1_recomp PRIVATE
        -O3 -DNDEBUG -march=x86-64-v3 -mtune=znver2 -ffp-contract=off
        -include rex/platform/exceptions.h
    )
    add_custom_command(TARGET rb1 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:rexruntime>" "$<TARGET_FILE_DIR:rb1>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:rexgpu-xenos>" "$<TARGET_FILE_DIR:rb1>/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:rexgpu-xenos>" "$<TARGET_FILE_DIR:rb1>/librexgpu-xenos-rb1.so"
        VERBATIM)
    add_dependencies(rb1 rexgpu-xenos)
endif()

# The SDK's Windows entry point is wWinMain.  Select the Unicode MinGW CRT
# startup so the linker looks for that entry point instead of WinMain.
if(MINGW)
    target_link_options(rb1 PRIVATE -municode)

    # Ship the LLVM-MinGW C++ runtime beside the executable.  This keeps the
    # build self-contained on Windows systems without LLVM-MinGW installed.
    get_filename_component(RB1_MINGW_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(RB1_RUNTIME_DLL IN ITEMS libc++.dll libunwind.dll libwinpthread-1.dll)
        if(EXISTS "${RB1_MINGW_BIN}/${RB1_RUNTIME_DLL}")
            add_custom_command(TARGET rb1 POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${RB1_MINGW_BIN}/${RB1_RUNTIME_DLL}"
                    "$<TARGET_FILE_DIR:rb1>"
            )
        endif()
    endforeach()

    # The SDK attaches its runtime staging step to the executable link. When
    # only the runtime DLL changes, however, rb1 itself may be up-to-date and
    # the old DLL would otherwise remain next to the executable. Stage it as a
    # first-class dependency for incremental builds as well.
    if(TARGET rexruntime)
        add_custom_target(rb1_runtime_stage
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:rexruntime>"
                "$<TARGET_FILE_DIR:rb1>/$<TARGET_FILE_NAME:rexruntime>"
            DEPENDS rexruntime
            VERBATIM
        )
        add_dependencies(rb1 rb1_runtime_stage)
    endif()

    # MinGW prefixes the plugin binary with "lib", while the runtime loader
    # intentionally uses the platform-neutral plugin name. Keep the SDK's
    # automatic copy and stage the RB1 loader-facing filename as well.
    if(TARGET rexgpu-xenos)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(RB1_GPU_LOADER_FILE "rexgpu-xenos-rb1d.dll")
        else()
            set(RB1_GPU_LOADER_FILE "rexgpu-xenos-rb1.dll")
        endif()
        # Keep the loader-facing DLL current even when only the graphics
        # backend is rebuilt. rexgpu-xenos is declared in the SDK subdirectory,
        # so a root-level staging target is needed rather than a POST_BUILD
        # command attached directly to that foreign target.
        add_custom_target(rb1_gpu_plugin_stage
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:rexgpu-xenos>"
                "$<TARGET_FILE_DIR:rb1>/${RB1_GPU_LOADER_FILE}"
            DEPENDS rexgpu-xenos
            VERBATIM
        )
        add_dependencies(rb1 rb1_gpu_plugin_stage)
    endif()
endif()

# The installer and updater (ISO of the user -> assets; releases of GitHub). It uses the SDL3 and
# ImGui of the SDK, with the SDL renderer: no GPU plugin.
add_executable(rb1-launcher WIN32
    launcher/main.cpp
    launcher/platform.cpp
    launcher/install.cpp
    launcher/update.cpp launcher/soft_renderer.cpp
    ${REXSDK_DIR}/thirdparty/imgui/backends/imgui_impl_sdl3.cpp)
target_include_directories(rb1-launcher PRIVATE
    ${REXSDK_DIR}/thirdparty/imgui
    ${REXSDK_DIR}/thirdparty/imgui/backends)
target_link_libraries(rb1-launcher PRIVATE imgui SDL3::SDL3)
if(WIN32)
    # One file that runs on its own (no libc++.dll of the game, which an update replaces).
    target_link_options(rb1-launcher PRIVATE -static)
endif()
# Next to rb1, with the AFL indexes that name the files of the AFS packs.
add_custom_command(TARGET rb1-launcher POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/launcher/afl $<TARGET_FILE_DIR:rb1-launcher>/afl)
