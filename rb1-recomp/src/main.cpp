#include "generated/rb1_init.h"
#include "rb1_app.h"

REX_DEFINE_APP(rb1, Rb1App::Create)

#ifdef _WIN32
// In laptops with two GPUs, the drivers of NVIDIA (Optimus) and AMD (PowerXpress) give the
// powerful one to the programs that export these. They only look at the executable, not at the
// libraries (the SDK exports them from one, without effect).
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif
