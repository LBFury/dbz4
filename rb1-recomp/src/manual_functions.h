#pragma once

#include <cstdint>

struct PPCContext;

namespace rb1 {

// Small callable entry points referenced through RB1 data/vtables that are not
// discovered as standalone functions by ReXGlue's static scanner.
void Sub824351B8(PPCContext& ctx, uint8_t* base);
void Sub8241F5B0(PPCContext& ctx, uint8_t* base);

}  // namespace rb1

// Mid-assembly hook used by the generated queue-progress polling loop.
// This is intentionally outside the rb1 namespace because codegen emits the
// configured hook name verbatim.
void Rb1GuestPollPause();
