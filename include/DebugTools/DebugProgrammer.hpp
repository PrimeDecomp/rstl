#ifndef _DEBUGTOOLS_DEBUGPROGRAMMER
#define _DEBUGTOOLS_DEBUGPROGRAMMER

#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/Basics/CStopwatch.hpp"
#include "Kyoto/CResFactory.hpp"
#include "Kyoto/CSimplePool.hpp"
#include "Kyoto/Graphics/CGX.hpp"
#include <dolphin/os.h>
#include <stdio.h>

#ifndef TARGET_PC
struct SGPPerf0Metric {
  const char* mName;
  GXPerf0 mMetric;
};
struct SGPPerf1Metric {
  const char* mName;
  GXPerf1 mMetric;
};

static const SGPPerf0Metric skDebugPerf0Options[] = {
    {"PERF0_NONE", GX_PERF0_NONE},
    {"PERF0_VERTICES", GX_PERF0_VERTICES},
    {"PERF0_CLIP_VTX", GX_PERF0_CLIP_VTX},
    {"PERF0_CLIP_CLKS", GX_PERF0_CLIP_CLKS},
    {"PERF0_XF_WAIT_IN", GX_PERF0_XF_WAIT_IN},
    {"PERF0_XF_WAIT_OUT", GX_PERF0_XF_WAIT_OUT},
    {"PERF0_XF_XFRM_CLKS", GX_PERF0_XF_XFRM_CLKS},
    {"PERF0_XF_LIT_CLKS", GX_PERF0_XF_LIT_CLKS},
    {"PERF0_XF_BOT_CLKS", GX_PERF0_XF_BOT_CLKS},
    {"PERF0_XF_REGLD_CLKS", GX_PERF0_XF_REGLD_CLKS},
    {"PERF0_XF_REGRD_CLKS", GX_PERF0_XF_REGRD_CLKS},
    {"PERF0_CLIP_RATIO", GX_PERF0_CLIP_RATIO},
    {"PERF0_TRIANGLES", GX_PERF0_TRIANGLES},
    {"PERF0_TRIANGLES_CULLED", GX_PERF0_TRIANGLES_CULLED},
    {"PERF0_TRIANGLES_PASSED", GX_PERF0_TRIANGLES_PASSED},
    {"PERF0_TRIANGLES_SCISSORED", GX_PERF0_TRIANGLES_SCISSORED},
    {"PERF0_TRIANGLES_0TEX", GX_PERF0_TRIANGLES_0TEX},
    {"PERF0_TRIANGLES_1TEX", GX_PERF0_TRIANGLES_1TEX},
    {"PERF0_TRIANGLES_2TEX", GX_PERF0_TRIANGLES_2TEX},
    {"PERF0_TRIANGLES_3TEX", GX_PERF0_TRIANGLES_3TEX},
    {"PERF0_TRIANGLES_4TEX", GX_PERF0_TRIANGLES_4TEX},
    {"PERF0_TRIANGLES_5TEX", GX_PERF0_TRIANGLES_5TEX},
    {"PERF0_TRIANGLES_6TEX", GX_PERF0_TRIANGLES_6TEX},
    {"PERF0_TRIANGLES_7TEX", GX_PERF0_TRIANGLES_7TEX},
    {"PERF0_TRIANGLES_8TEX", GX_PERF0_TRIANGLES_8TEX},
    {"PERF0_TRIANGLES_0CLR", GX_PERF0_TRIANGLES_0CLR},
    {"PERF0_TRIANGLES_1CLR", GX_PERF0_TRIANGLES_1CLR},
    {"PERF0_TRIANGLES_2CLR", GX_PERF0_TRIANGLES_2CLR},
    {"PERF0_QUAD_0CVG", GX_PERF0_QUAD_0CVG},
    {"PERF0_QUAD_NON0CVG", GX_PERF0_QUAD_NON0CVG},
    {"PERF0_QUAD_1CVG", GX_PERF0_QUAD_1CVG},
    {"PERF0_QUAD_2CVG", GX_PERF0_QUAD_2CVG},
    {"PERF0_QUAD_3CVG", GX_PERF0_QUAD_3CVG},
    {"PERF0_QUAD_4CVG", GX_PERF0_QUAD_4CVG},
    {"PERF0_AVG_QUAD_CNT", GX_PERF0_AVG_QUAD_CNT},
    {"PERF0_CLOCKS", GX_PERF0_CLOCKS},
};
const int skDebugNumPerf0Entries = sizeof(skDebugPerf0Options) / sizeof(skDebugPerf0Options[0]);

static const SGPPerf1Metric skDebugPerf1Options[] = {
    {"PERF1_NONE", GX_PERF1_NONE},
    {"PERF1_TEXELS", GX_PERF1_TEXELS},
    {"PERF1_TX_IDLE", GX_PERF1_TX_IDLE},
    {"PERF1_TX_REGS", GX_PERF1_TX_REGS},
    {"PERF1_TX_MEMSTALL", GX_PERF1_TX_MEMSTALL},
    {"PERF1_TC_CHECK1_2", GX_PERF1_TC_CHECK1_2},
    {"PERF1_TC_CHECK3_4", GX_PERF1_TC_CHECK3_4},
    {"PERF1_TC_CHECK5_6", GX_PERF1_TC_CHECK5_6},
    {"PERF1_TC_CHECK7_8", GX_PERF1_TC_CHECK7_8},
    {"PERF1_TC_MISS", GX_PERF1_TC_MISS},
    {"PERF1_VC_ELEMQ_FULL", GX_PERF1_VC_ELEMQ_FULL},
    {"PERF1_VC_MISSQ_FULL", GX_PERF1_VC_MISSQ_FULL},
    {"PERF1_VC_MEMREQ_FULL", GX_PERF1_VC_MEMREQ_FULL},
    {"PERF1_VC_STATUS7", GX_PERF1_VC_STATUS7},
    {"PERF1_VC_MISSREP_FULL", GX_PERF1_VC_MISSREP_FULL},
    {"PERF1_VC_STREAMBUF_LOW", GX_PERF1_VC_STREAMBUF_LOW},
    {"PERF1_VC_ALL_STALLS", GX_PERF1_VC_ALL_STALLS},
    {"PERF1_VERTICES", GX_PERF1_VERTICES},
    {"PERF1_FIFO_REQ", GX_PERF1_FIFO_REQ},
    {"PERF1_CALL_REQ", GX_PERF1_CALL_REQ},
    {"PERF1_VC_MISS_REQ", GX_PERF1_VC_MISS_REQ},
    {"PERF1_CP_ALL_REQ", GX_PERF1_CP_ALL_REQ},
    {"PERF1_CLOCKS", GX_PERF1_CLOCKS},
};
const int skDebugNumPerf1Entries = sizeof(skDebugPerf1Options) / sizeof(skDebugPerf1Options[0]);

#endif

struct SDebugDrawMetrics {
  typedef void (*FReport)(void*, const char*);
  double mUpdateTime;
  double mCpuTime;
  double mGpuTime;

#ifndef TARGET_PC
  u32 mPerf0, mPerf1, mCheck, mMiss, mStall;

  static const char* MetricName(uint option) {
    return skDebugPerf0Options[option % skDebugNumPerf0Entries].mName;
  }

  static void Begin(uint choice) {
    CGX::SetGPMetric(skDebugPerf0Options[choice % skDebugNumPerf0Entries].mMetric,
                     skDebugPerf1Options[choice % skDebugNumPerf1Entries].mMetric);
    if (choice != 0) {
      CGX::ClearGPMetric();
      CGX::SetVCacheMetric(GX_VC_ALL);
      CGX::ClearVCacheMetric();
    }
  }

  void ReportCounters(uint choice, FReport report, void* context) const {
    if (!choice)
      return;
    char text[256];
    sprintf(text, "UT %.4f DTCPU %.4f GPU %.4f", mUpdateTime, mCpuTime, mGpuTime);
    report(context, text);
    sprintf(text, "%s: %u %s: %u", MetricName(choice), mPerf0,
            skDebugPerf1Options[choice % skDebugNumPerf1Entries].mName, mPerf1);
    report(context, text);
    sprintf(text, "VC Check:%u Miss:%u Stall:%u", mCheck, mMiss, mStall);
    report(context, text);
  }
#endif

  void End(double update, CStopwatch& timer, int metrics, uint choice) {
    mUpdateTime = update;
    mCpuTime = timer.GetElapsedTime();
    // CPU-only timing does not need a GPU completion barrier.
    if (choice || metrics == 2 || metrics == 3)
      CGX::DrawDone();
    mGpuTime = timer.GetElapsedTime();
#ifndef TARGET_PC
    if (choice) {
      CGX::ReadGPMetric(&mPerf0, &mPerf1);
      CGX::ReadVCacheMetric(&mCheck, &mMiss, &mStall);
    }
#endif
  }

  void ReportTimes(int metrics, float frameRate, FReport report, void* context) const {
    if (!metrics)
      return;
    char text[256];
    const double total = mUpdateTime + mGpuTime;
    sprintf(text, "FPS: %.1f  Update: %.2f ms", total > 0.0 ? 1.0 / total : 0.0,
            mUpdateTime * 1000.0);
    report(context, text);
    if (metrics == 1 || metrics == 3) {
      sprintf(text, "CPU draw: %.2f ms (%.1f%% frame)", mCpuTime * 1000.0,
              mCpuTime * frameRate * 100.0);
      report(context, text);
    }
    if (metrics == 2 || metrics == 3) {
      sprintf(text, "GPU complete: %.2f ms (%.1f%% frame)", mGpuTime * 1000.0,
              mGpuTime * frameRate * 100.0);
      report(context, text);
    }
  }
};

inline void DumpDebugPool(CSimplePool* pool, CResFactory* factory, bool texturesOnly) {
  if (!pool)
    return;
  const rstl::vector< SObjectTag > tags = pool->GetReferencedTags();
  if (texturesOnly)
    OSReport("Loaded textures:\n");
  else
    OSReport("Simple pool: %d referenced resources\n", tags.size());
  for (int i = 0; i < tags.size(); ++i) {
    const SObjectTag& tag = tags[i];
    if (texturesOnly && tag.GetType() != 'TXTR')
      continue;
    const bool loaded = pool->ObjectIsLive(tag);
    if (texturesOnly && !loaded)
      continue;
    OSReport("%s %s %s %u bytes (PAK)\n", SObjectTag::Type2Text(tag.GetType()),
             ASSET_ID_TO_HEX_STRING(tag.GetId()), loaded ? "loaded" : "unloaded",
             factory && factory->CanBuild(tag) ? factory->ResourceSize(tag) : 0);
  }
}

#endif
