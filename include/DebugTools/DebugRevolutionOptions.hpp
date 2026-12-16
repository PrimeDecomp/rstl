#ifndef _DEBUGTOOLS_DEBUGREVOLUTIONOPTIONS
#define _DEBUGTOOLS_DEBUGREVOLUTIONOPTIONS

#include "rstl/RstlVersions.h"

#if RSTL_VERSION >= RSTL_R3IJ && !defined(TARGET_PC)
#include <revolution/kpad.h>
#include <revolution/os.h>

static const char skDebugDPDName[] = "DPD distance";
static const float skDebugDPDStep = 0.05f;

inline float GetDebugDPDDistance() { return kp_obj_interval; }

inline void SetDebugDPDDistance(float distance) {
  // Use whole steps so repeated adjustments can reach both endpoints.
  const int step = static_cast< int >(distance / skDebugDPDStep + 0.5f);
  const BOOL enabled = OSDisableInterrupts();
  __KPADSetObjInterval(step * skDebugDPDStep);
  // The retail SDK caches the distance parameters at controller reset.
  for (int i = 0; i < WPAD_MAX_CONTROLLERS; ++i) {
    inside_kpads[i].err_dist_min = kp_err_dist_min;
    inside_kpads[i].dist_vv1 = kp_dist_vv1;
  }
  OSRestoreInterrupts(enabled);
}
#endif

#endif
