// Writes every decoded frame of a WMV as tightly packed NV12 to stdout, using
// the same Media Foundation path as src/graphics/d3d12/host_wmv_decoder.cpp.
// Only for preparing data on Windows: see convert_movie.py.
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <cstdio>

static int Fail(const char* what, HRESULT hr) {
  std::fprintf(stderr, "%s: %08lX\n", what, static_cast<unsigned long>(hr));
  return 1;
}

int wmain(int argc, wchar_t** argv) {
  if (argc != 2) {
    std::fprintf(stderr, "usage: dump_wmv_nv12 <movie.wmv> > frames.nv12\n");
    return 2;
  }
  _setmode(_fileno(stdout), _O_BINARY);
  HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  if (FAILED(hr)) return Fail("CoInitializeEx", hr);
  hr = MFStartup(MF_VERSION);
  if (FAILED(hr)) return Fail("MFStartup", hr);
  IMFSourceReader* reader = nullptr;
  hr = MFCreateSourceReaderFromURL(argv[1], nullptr, &reader);
  if (FAILED(hr)) return Fail("MFCreateSourceReaderFromURL", hr);
  const DWORD video = static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
  reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
  reader->SetStreamSelection(video, TRUE);
  IMFMediaType* type = nullptr;
  MFCreateMediaType(&type);
  type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
  type->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
  hr = reader->SetCurrentMediaType(video, nullptr, type);
  if (FAILED(hr)) return Fail("SetCurrentMediaType", hr);
  IMFMediaType* active = nullptr;
  hr = reader->GetCurrentMediaType(video, &active);
  if (FAILED(hr)) return Fail("GetCurrentMediaType", hr);
  UINT32 width = 0, height = 0, rate_n = 0, rate_d = 0;
  MFGetAttributeSize(active, MF_MT_FRAME_SIZE, &width, &height);
  MFGetAttributeRatio(active, MF_MT_FRAME_RATE, &rate_n, &rate_d);
  const INT32 stride = static_cast<INT32>(MFGetAttributeUINT32(active, MF_MT_DEFAULT_STRIDE, width));
  std::fprintf(stderr, "%ux%u stride %d rate %u/%u\n", width, height, stride, rate_n, rate_d);
  if (stride < static_cast<INT32>(width)) return Fail("stride", E_FAIL);
  unsigned frames = 0;
  for (;;) {
    DWORD stream = 0, flags = 0;
    LONGLONG time = 0;
    IMFSample* sample = nullptr;
    hr = reader->ReadSample(video, 0, &stream, &flags, &time, &sample);
    if (FAILED(hr)) return Fail("ReadSample", hr);
    if (flags & MF_SOURCE_READERF_ENDOFSTREAM) break;
    if (!sample) continue;
    IMFMediaBuffer* buffer = nullptr;
    BYTE* data = nullptr;
    DWORD maximum = 0, length = 0;
    hr = sample->ConvertToContiguousBuffer(&buffer);
    if (SUCCEEDED(hr)) hr = buffer->Lock(&data, &maximum, &length);
    if (FAILED(hr)) return Fail("Lock", hr);
    if (length < static_cast<DWORD>(stride) * (height + height / 2)) return Fail("length", E_FAIL);
    for (UINT32 row = 0; row < height + height / 2; ++row) {
      if (std::fwrite(data + static_cast<size_t>(row) * stride, 1, width, stdout) != width) return 1;
    }
    buffer->Unlock();
    buffer->Release();
    sample->Release();
    ++frames;
  }
  std::fprintf(stderr, "frames %u\n", frames);
  return 0;
}
