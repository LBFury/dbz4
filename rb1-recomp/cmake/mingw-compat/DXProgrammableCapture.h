#pragma once

// The Windows 10 SDK provides this tiny optional PIX/Visual Studio graphics
// capture interface. llvm-mingw intentionally omits it, although DXGI's
// DXGIGetDebugInterface1 can still return it when a capture tool is attached.
#include <unknwn.h>

#ifndef __IDXGraphicsAnalysis_INTERFACE_DEFINED__
#define __IDXGraphicsAnalysis_INTERFACE_DEFINED__

MIDL_INTERFACE("9f251514-9d4d-4902-9d60-18988ab7d4b5")
IDXGraphicsAnalysis : public IUnknown {
 public:
  STDMETHOD_(void, BeginCapture)() PURE;
  STDMETHOD_(void, EndCapture)() PURE;
};

inline constexpr IID IID_IDXGraphicsAnalysis = {
    0x9f251514, 0x9d4d, 0x4902, {0x9d, 0x60, 0x18, 0x98, 0x8a, 0xb7, 0xd4, 0xb5}};

#endif  // __IDXGraphicsAnalysis_INTERFACE_DEFINED__
