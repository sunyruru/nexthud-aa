// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Build check only: kombidec.h and nhstate.h compiled with NEXTHUD's head-unit flags (ARMv7 QNX, freestanding, -Os). The
// object must import nothing (no libc helper such as __aeabi_uidiv / __aeabi_uldivmod / memcpy).
#include "kombidec.h"
#include "nhstate.h"

alignas(8) static kd::Guide g_guide;
alignas(8) static char g_state[2048];

extern "C" unsigned armcheck(unsigned method, const unsigned char *body, unsigned len, unsigned now) {
  kd::frame(g_guide, method, body, len);
  return nh::write(g_guide, now, g_state, sizeof g_state);
}
extern "C" void armcheck_reset(void) { kd::reset(g_guide); }
