#define RS_TTOKEN_FILE "TToken.H"

#include "Kyoto/Graphics/CGX.hpp"
#include "Kyoto/Graphics/CGraphicsPalette.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/CFactoryFnReturn.hpp"
#include "Kyoto/CFrameDelayedKiller.hpp"
#include "Kyoto/Graphics/DolphinGPUMemory.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#include "rstl/RstlVersions.h"

#include "dolphin/gx.h"
#include "dolphin/os.h"

uint CGraphicsPalette::sCurrentFrameCount = 0;

static inline GXTlutFmt format_to_format(EPaletteFormat format) {
  return static_cast< GXTlutFmt >(format);
}

#if RSTL_KYOTO_PALETTE_GPU_MEMORY
ushort* CGraphicsPalette::AllocateEntries(int numEntries, int useGPUMemory) {
  if (useGPUMemory == 1) {
    return static_cast< ushort* >(GPUMemory::EnsureAllocation(numEntries * sizeof(ushort)));
  }

  return static_cast< ushort* >(rs_aligned_new_mem2_line(numEntries * sizeof(ushort), 32));
}

CGraphicsPalette::CGraphicsPalette(EPaletteFormat format, int numEntries, int useGPUMemory)
#else
CGraphicsPalette::CGraphicsPalette(EPaletteFormat format, int numEntries)
#endif
: mFmt(format)
#if RSTL_PRIME1
#if NONMATCHING
, mFrameLoaded(0)
#endif
#endif

, mEntryCount(numEntries)
#if RSTL_KYOTO_PALETTE_GPU_MEMORY
, mEntries(AllocateEntries(numEntries, useGPUMemory))
#else
, mEntries(static_cast< ushort* >(rs_aligned_new_mem2_line(numEntries * sizeof(ushort), 32)))
#endif
#if RSTL_PRIME1 && NONMATCHING
, mTlutObj()
#endif

, mLocked(false)
#if RSTL_KYOTO_PALETTE_GPU_MEMORY
, mUsesGPUMemory(useGPUMemory == 1)
#endif
{
  CGX::InitTlutObj(&mTlutObj, mEntries.get(), format_to_format(mFmt), mEntryCount);
}

CGraphicsPalette::CGraphicsPalette(CInputStream& in)
#if RSTL_PRIME1
: mFmt(EPaletteFormat(in.ReadLong()))
#if NONMATCHING
, mFrameLoaded(0)
#endif
, mEntryCount(in.Get< short >() * in.Get< short >())
#else
: mFmt(EPaletteFormat(in.ReadInt32()))
, mEntryCount(in.ReadInt16() * in.ReadInt16())
#endif
, mEntries(static_cast< ushort* >(rs_aligned_new_mem2_line(mEntryCount * sizeof(ushort), 57)))
#if RSTL_PRIME1 && NONMATCHING
, mTlutObj()
#endif

, mLocked(false)
#if RSTL_KYOTO_PALETTE_GPU_MEMORY
, mUsesGPUMemory(false)
#endif
{
  in.Get(reinterpret_cast< uchar* >(mEntries.get()), mEntryCount * sizeof(ushort));
  CGX::InitTlutObj(&mTlutObj, mEntries.get(), format_to_format(mFmt), mEntryCount);
  DCFlushRange(mEntries.get(), mEntryCount * sizeof(ushort));
}

#if !RSTL_PRIME1_DEMO
CGraphicsPalette::~CGraphicsPalette() {
#if RSTL_KYOTO_PALETTE_GPU_MEMORY
  ReleaseEntries();
#elif defined(TARGET_PC)
  CGX::DestroyTlutObj(&mTlutObj);
  CFrameDelayedKiller::ScheduleDeletion(CFrameDelayedKiller::kWhichFrame_NextFrame,
                                        mEntries.release());
#else
  const uint frameDiff = sCurrentFrameCount - mFrameLoaded;
  if (frameDiff < 2) {
    CFrameDelayedKiller::ScheduleDeletion(frameDiff > 0
                                              ? CFrameDelayedKiller::kWhichFrame_ThisFrame
                                              : CFrameDelayedKiller::kWhichFrame_NextFrame,
                                          mEntries.release());
  }
#endif
}
#endif

#if RSTL_KYOTO_PALETTE_GPU_MEMORY
void CGraphicsPalette::ReleaseEntries() {
  if (mEntries.get() != nullptr) {
    if (mUsesGPUMemory) {
      GPUMemory::ReleaseAllocation();
      mEntries.release();
    } else {
      const uint frameDiff = sCurrentFrameCount - mFrameLoaded;
      if (frameDiff < 2) {
        CFrameDelayedKiller::ScheduleDeletion(frameDiff > 0
                                                  ? CFrameDelayedKiller::kWhichFrame_ThisFrame
                                                  : CFrameDelayedKiller::kWhichFrame_NextFrame,
                                              mEntries.release());
      } else {
        mEntries = nullptr;
      }
    }
  }
}
#endif

void CGraphicsPalette::Load() const {
  CGX::LoadTlut(const_cast< GXTlutObj* >(&mTlutObj), GX_TLUT0);
#if !RSTL_PRIME1_DEMO
  mFrameLoaded = sCurrentFrameCount;
#endif
}

#if defined(TARGET_PC)
void* CGraphicsPalette::Lock() {
  // AuroraGXSync();
  mLocked = true;
  return mEntries.get();
}
#endif

void CGraphicsPalette::UnLock() {
#if !RSTL_KYOTO_PALETTE_GPU_MEMORY
  DCStoreRange(mEntries.get(), mEntryCount * sizeof(ushort));
#endif
#if defined(TARGET_PC)
  CGX::InitTlutObjData(&mTlutObj, mEntries.get());
#else
  CGX::InitTlutObj(&mTlutObj, mEntries.get(), format_to_format(mFmt), mEntryCount);
#endif
  DCFlushRange(mEntries.get(), mEntryCount * sizeof(ushort));
  mLocked = false;
}

#if RSTL_KYOTO_PALETTE_GPU_MEMORY
ushort* CGraphicsPalette::GetPaletteData() { return mEntries.get(); }
#endif

#if RSTL_KYOTO_BUFFER_FACTORIES
// Guessed name
CFactoryFnReturn FPaletteFactory(const SObjectTag& tag, const rstl::auto_ptr< uchar >& data,
                                 int length, const CVParamTransfer& xfer) {
  CMemoryInStream in(data.get(), length);
  return rs_new_line(136) CGraphicsPalette(in);
}
#endif
