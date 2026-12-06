#pragma once

// llvm-mingw's UCRT headers do not provide MSVC's <crtversion.h>.  FFmpeg
// includes it only to gate workarounds for pre-Visual-Studio-2015 CRTs; with
// no _VC_CRT_MAJOR_VERSION declaration, those workarounds stay disabled.
