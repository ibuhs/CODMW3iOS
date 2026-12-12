// Call of Duty: Modern Warfare 3: game-specific host code.
//
// Every address belongs to default.xex 0.0.0.2 (title 415608CB, media 30775D59),
// as pinned in disc-manifest.json.

#include "codmw3_pch.h"

#include <cstdint>

// AI state machine: an actor's state (the word at 16 + 4 * depth, with the depth at +64) selects a
// 28-byte entry in its type's state table (the type at +8), and this function jumps to the entry's
// first handler. ReXGlue 0.13.1 took the jump for a switch inside the function, read null targets
// and compiled it to a trap, so the game would die the first time an actor entered a state through
// it. Call of Duty: Ghosts has the same function and did. The replacement runs the same
// instructions and tail calls the handler, as the console does.
REX_HOOK_RAW(sub_821CF6C8) {
  ctx.r11.u64 = REX_LOAD_U32(ctx.r3.u32 + 64);
  ctx.r9.u64 = REX_LOAD_U32(ctx.r3.u32 + 8);
  ctx.r8.u64 = ctx.r11.u64 + 4;
  ctx.r5.u64 = static_cast<uint32_t>(ctx.r9.u32 << 2);
  ctx.r6.u64 = static_cast<uint32_t>(ctx.r8.u32 << 2);
  ctx.r7.s64 = -2108686336 + 8592;  // the state tables, one pointer per type
  ctx.r11.u64 = REX_LOAD_U32(ctx.r6.u32 + ctx.r3.u32);
  ctx.r10.u64 = REX_LOAD_U32(ctx.r5.u32 + ctx.r7.u32);
  ctx.r9.u64 = ctx.r11.u64 * 28;
  ctx.r8.u64 = REX_LOAD_U32(ctx.r9.u32 + ctx.r10.u32);
  ctx.ctr.u64 = ctx.r8.u64;
  REX_MUSTTAIL return rex::ppc::ResolveFunction(ctx.ctr.u32)(ctx, base);
}
