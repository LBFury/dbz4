# Cross-compiles for SteamOS (Steam Runtime 3 "sniper", glibc 2.31) with the same
# portable Clang used for Windows. libstdc++ 14 is linked statically, libgcc_s is shared so exceptions may cross libraries.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
# RB1_TOOLS: folder with steamrt-sniper/sysroot (Steam Runtime 3 "sniper" SDK sysroot) and
# llvm-mingw-20260826/llvm-mingw-20260826-ucrt-x86_64 (Clang). -DRB1_TOOLS=... or the RB1_TOOLS
# environment variable.
if(NOT RB1_TOOLS)
  set(RB1_TOOLS "$ENV{RB1_TOOLS}")
endif()
if(NOT RB1_TOOLS)
  message(FATAL_ERROR "Set RB1_TOOLS to the folder with steamrt-sniper/ and llvm-mingw-20260826/")
endif()
set(ENV{RB1_TOOLS} "${RB1_TOOLS}")  # Also for the try_compile projects.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES RB1_TOOLS)
set(RB1_PORTABLE "${RB1_TOOLS}")
set(CMAKE_SYSROOT "${RB1_PORTABLE}/steamrt-sniper/sysroot")
set(RB1_LLVM "${RB1_PORTABLE}/llvm-mingw-20260826/llvm-mingw-20260826-ucrt-x86_64/bin")
set(CMAKE_C_COMPILER "${RB1_LLVM}/clang.exe")
set(CMAKE_CXX_COMPILER "${RB1_LLVM}/clang++.exe")
set(CMAKE_C_COMPILER_TARGET x86_64-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET x86_64-linux-gnu)
set(CMAKE_AR "${RB1_LLVM}/llvm-ar.exe" CACHE FILEPATH "")
set(CMAKE_RANLIB "${RB1_LLVM}/llvm-ranlib.exe" CACHE FILEPATH "")
set(CMAKE_STRIP "${RB1_LLVM}/llvm-strip.exe" CACHE FILEPATH "")
set(RB1_GCC "--gcc-install-dir=${CMAKE_SYSROOT}/usr/lib/gcc-14/lib/gcc/x86_64-linux-gnu/14")
set(CMAKE_C_FLAGS_INIT "\"${RB1_GCC}\" --rtlib=libgcc --unwindlib=libgcc --stdlib=libstdc++ -Wno-unused-command-line-argument -march=x86-64-v3 -mtune=znver2")
set(CMAKE_CXX_FLAGS_INIT "${CMAKE_C_FLAGS_INIT}")
foreach(kind EXE SHARED MODULE)
  set(CMAKE_${kind}_LINKER_FLAGS_INIT "-fuse-ld=lld -static-libstdc++ -shared-libgcc -Wl,--exclude-libs,libstdc++.a")
endforeach()
set(CMAKE_FIND_ROOT_PATH "${CMAKE_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(CMAKE_LIBRARY_ARCHITECTURE x86_64-linux-gnu)
set(PKG_CONFIG_EXECUTABLE "${CMAKE_CURRENT_LIST_DIR}/pkgconf.bat" CACHE FILEPATH "" FORCE)
set(ENV{RB1_SYSROOT} "${CMAKE_SYSROOT}")

# SDL opens these libraries at run time. The sysroot has no symbolic links on Windows, so name the
# versioned files: the unversioned ones only exist on development systems, not in Steam's runtime.
foreach(lib "ASOUND=asound.so.2" "JACK=jack.so.0" "PIPEWIRE_0.3=pipewire-0.3.so.0" "PULSE=pulse.so.0"
        "X11=X11.so.6" "XCURSOR=Xcursor.so.1" "XEXT=Xext.so.6" "XFIXES=Xfixes.so.3" "XI=Xi.so.6"
        "XRANDR=Xrandr.so.2" "XSS=Xss.so.1" "XTST=Xtst.so.6" "UDEV=udev.so.1" "THAI=thai.so.0"
        "FRIBIDI=fribidi.so.0")
  string(REGEX MATCH "^([^=]+)=(.+)$" _ "${lib}")
  set(rb1_lib "${CMAKE_SYSROOT}/usr/lib/x86_64-linux-gnu/lib${CMAKE_MATCH_2}")
  if(EXISTS "${rb1_lib}")
    set(${CMAKE_MATCH_1}_LIB "${rb1_lib}" CACHE FILEPATH "" FORCE)
  else()
    message(WARNING "Missing ${rb1_lib}")
  endif()
endforeach()
