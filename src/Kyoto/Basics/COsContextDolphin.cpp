#include "Kyoto/Graphics/CGX.hpp"
#include "Kyoto/Basics/COsContext.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "rstl/RstlVersions.h"

#include "dolphin/gx.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#if !RSTL_KYOTO_OS_CONTEXT_ARENA_BLOCK
#include <string.h>
#endif

#if defined(TARGET_PC)
#include "Metaforce/Display.hpp"
#endif

#if RSTL_KYOTO_WII_OS_CONTEXT
#include "dolphin/os/OSArena.h"
#include "revolution/sc.h"

// Guessed names for the private system-configuration helpers.
static void EnsureSystemConfigReady() {
  static bool initialized = false;
  if (!initialized) {
    SCInit();
    initialized = true;
  }
  while (SCCheckStatus() == 1) {
  }
}

static int GetSystemLanguage() {
  EnsureSystemConfigReady();
  const uint language = SCGetLanguage();
  if (language < 1 || language > 6) {
    return 0;
  }
  return language - 1;
}

#if RSTL_KYOTO_OS_CONTEXT_ASPECT_RATIO
static COsContext::EAspectRatio GetSystemAspectRatio() {
  EnsureSystemConfigReady();
  return static_cast< COsContext::EAspectRatio >(SCGetAspectRatio() == 1);
}
#endif
#endif

#if RSTL_KYOTO_ECHOES_JAPAN
// Guessed name. NTSC-J takes this much from the graphics arena block and FIFO.
extern const uint kJapanGraphicsReduction = 0x25800;
#endif

COsContext::COsContext(bool, bool)
#if RSTL_KYOTO_OS_CONTEXT_LANGUAGE
#if RSTL_KYOTO_WII_OS_CONTEXT
: mLanguage((RSTL_VERSION >= RSTL_R3IJ && RSTL_VERSION < RSTL_R3ME_00) ? kLang_Japanese : GetSystemLanguage())
#if RSTL_KYOTO_OS_CONTEXT_ASPECT_RATIO
, mAspectRatio(GetSystemAspectRatio())
#endif
#if RSTL_KYOTO_OS_CONTEXT_EXTRA_ARENA_FIELD
, x20_(0)
#endif
, mMem1ArenaLo(nullptr)
, mMem1ArenaHi(nullptr)
, mMem1ArenaCurrent(nullptr)
#elif RSTL_KYOTO_ECHOES_JAPAN || !RSTL_KYOTO_OS_CONTEXT_ARENA_BLOCK
: mLanguage(kLang_Japanese)
#else
: mLanguage(OSGetLanguage())
#endif
, mArenaLo1(nullptr)
, mArenaHi(nullptr)
, mArenaLo2(nullptr)
#if !RSTL_KYOTO_OS_CONTEXT_ARENA_BLOCK
, mFrameBuffer1(nullptr)
, mFrameBuffer2(nullptr)
, mFrameBufferSize(0)
#else
#if !RSTL_KYOTO_WII_OS_CONTEXT
, mArenaBlock(nullptr)
, x28_(nullptr)
#endif
, mArenaBlockSize(0)
#endif
#if RSTL_KYOTO_WII_OS_CONTEXT
, mFifo(nullptr)
, mFifoSize(0)
, mGpuBuffer(nullptr)
, mGpuBufferSize(0)
, mSpareFrameBuffer(nullptr)
, mSpareFrameBufferSize(0)
, mSpareTexture(nullptr)
, mSpareTextureFormat(GX_TF_RGB565)
, mSpareTextureSize(0)
, mFrameBuffer1(nullptr)
, mFrameBuffer2(nullptr)
, mFrameBufferSize(0)
#endif
#endif
{
  CBasics::Init();

  switch (OSGetConsoleType()) {
  case OS_CONSOLE_RETAIL1:
#if RSTL_KYOTO_WII_OS_CONTEXT
    mConsoleType = 4; // GameCube retail classification in the Wii engine.
#else
    mConsoleType = kCT_Retail;
#endif
    break;
  case OS_CONSOLE_DEVHW1:
    mConsoleType = kCT_Development1;
    break;
  case OS_CONSOLE_DEVHW2:
  case OS_CONSOLE_DEVHW3:
    mConsoleType = kCT_Development2Or3;
    break;
  case OS_CONSOLE_EMULATOR:
    mConsoleType = kCT_Emulator;
    break;
#if RSTL_KYOTO_WII_OS_CONTEXT
  // The Wii console classifications; original SDK constant names remain unresolved.
  case 0x10000010:
  case 0x10000011:
  case 0x10000012:
  case 0x10000020:
  case 0x10000021:
    mConsoleType = 3;
    break;
#endif
  }

#if RSTL_KYOTO_WII_OS_CONTEXT
  VIInit();
  VISetBlack(TRUE);
  int height;
  int fifoSize;
  int gpuBufferSize;
  if (VIGetTvFormat() == VI_PAL && !GetEuRgb60Mode()) {
    height = 528;
    fifoSize = 0x3d800;
    gpuBufferSize = RSTL_KYOTO_OS_CONTEXT_LARGE_GPU_BUFFER ? 0x64000 : 0x24000;
  } else {
    height = 448;
    fifoSize = 0x60000;
    gpuBufferSize = RSTL_KYOTO_OS_CONTEXT_LARGE_GPU_BUFFER ? 0x80000 : 0x40000;
  }
  mFifo = AllocFromMem1Arena(fifoSize);
  mFifoSize = fifoSize;
  mGpuBuffer = AllocFromMem1Arena(gpuBufferSize);
  mGpuBufferSize = gpuBufferSize;
  mSpareTextureSize = CGX::GetTexBufferSize(320, height / 2, mSpareTextureFormat, false, 0);
  mSpareTexture = AllocFromArena(mSpareTextureSize);
  mFrameBufferSize = height * 1280;
  mFrameBuffer1 = AllocFromArena(mFrameBufferSize);
  mFrameBuffer2 = AllocFromArena(mFrameBufferSize);
  mSpareFrameBufferSize = height * 1280;
  mSpareFrameBuffer = AllocFromArena(mSpareFrameBufferSize);
#elif RSTL_KYOTO_OS_CONTEXT_ARENA_BLOCK
  mArenaBlockSize = RSTL_VERSION == RSTL_GM8P_00 ? 0x23e000 : 0x1fe000;
#if RSTL_KYOTO_ECHOES_JAPAN
  mArenaBlockSize -= kJapanGraphicsReduction;
#endif
  mArenaBlock = AllocFromArena(mArenaBlockSize);
#endif
}

COsContext::~COsContext() {}

bool COsContext::Update() { return true; }

COsKeyState COsContext::GetOsKeyState(int key) const {
  return COsKeyState(key, false, false, false, false);
}

#if !RSTL_KYOTO_OS_CONTEXT_ARENA_BLOCK
int COsContext::OpenWindow(const char* title, int x, int y, int w, int h, bool fullscreen) {
  VIInit();
  GXRenderModeObj* rModeObj;

  switch (VIGetTvFormat()) {
  case VI_NTSC:
    rModeObj = IF_TARGET_PC_OR(metaforce::GetGXNtsc480IntDf(), &GXNtsc480IntDf);
#if !RSTL_KYOTO_OS_CONTEXT_LANGUAGE
    mFormat = 1;
#endif
    break;
#if !defined(TARGET_PC)
  case VI_PAL:
    rModeObj = &GXPal528IntDf;
#if !RSTL_KYOTO_OS_CONTEXT_LANGUAGE
    mFormat = 2;
#endif
    break;
  case VI_MPAL:
    rModeObj = &GXMpal480IntDf;
#if !RSTL_KYOTO_OS_CONTEXT_LANGUAGE
    mFormat = 3;
#endif
    break;
#endif
  }

  if (w > 0) {
    mRenderMode.viWidth = w;
  }
  if (h > 0) {
    mRenderMode.viHeight = h;
  }

  CGX::AdjustForOverscan(rModeObj, &mRenderMode, 0, 16);

  mLeft = mRenderMode.viXOrigin;
  mTop = mRenderMode.viYOrigin;
  mRight = mRenderMode.viWidth;
  mBottom = mRenderMode.viHeight;

#if defined(TARGET_PC)
  mFrameBuffer1 = reinterpret_cast< void* >(0xDEADBABEu);
  mFrameBuffer2 = reinterpret_cast< void* >(0xBABEDEADu);
#else
  mFrameBufferSize = (ushort)((mRenderMode.fbWidth + 15) & ~15) * mRenderMode.xfbHeight * 2;
  mFrameBuffer1 = OSAllocFromArenaLo(mFrameBufferSize, 32);
  mFrameBuffer2 = OSAllocFromArenaLo(mFrameBufferSize, 32);
  mArenaLo2 = OSGetArenaLo();
  mArenaLo1 = OSGetArenaLo();
  mArenaHi = OSGetArenaHi();
  mRenderMode.viWidth += 20;
  mRenderMode.viXOrigin -= 10;
#endif

  if (mProgressiveMode) {
    mRenderMode.viTVmode = VI_TVMODE_NTSC_PROG;
    mRenderMode.xFBmode = VI_XFBMODE_SF;
    uchar progressiveFilterPattern[7] = {4, 4, 16, 16, 16, 4, 4};
    memcpy(mRenderMode.vfilter, progressiveFilterPattern, 7);
  }
  VIConfigure(&mRenderMode);
  VIFlush();
  return -1;
}
#endif

#if RSTL_KYOTO_WII_OS_CONTEXT
void* COsContext::AllocFromMem1Arena(size_t sz) {
  void* result = OSAllocFromArenaLo(sz, 32);
  mMem1ArenaCurrent = OSGetMEM1ArenaLo();
  mMem1ArenaLo = OSGetMEM1ArenaLo();
  mMem1ArenaHi = OSGetMEM1ArenaHi();
  return result;
}
#endif

void* COsContext::AllocFromArena(size_t sz) {
#if defined(TARGET_PC)
  return operator new(sz);
#else
#if RSTL_KYOTO_WII_OS_CONTEXT
  void* ret = OSAllocFromMEM2ArenaLo(sz, 32);
  mArenaLo2 = OSGetMEM2ArenaLo();
  mArenaLo1 = OSGetMEM2ArenaLo();
  mArenaHi = OSGetMEM2ArenaHi();
#else
  void* ret = OSAllocFromArenaLo(sz, 32);
  mArenaLo2 = OSGetArenaLo();
  mArenaLo1 = OSGetArenaLo();
  mArenaHi = OSGetArenaHi();
#endif
  return ret;
#endif
}

#if RSTL_KYOTO_OS_CONTEXT_LANGUAGE
int COsContext::GetLanguage() const { return mLanguage; }

void COsContext::SetLanguage(int language) { mLanguage = language; }
#endif

#if RSTL_KYOTO_WII_OS_CONTEXT
bool COsContext::GetEuRgb60Mode() const {
  EnsureSystemConfigReady();
  return SCGetEuRgb60Mode() == 1;
}
#endif
