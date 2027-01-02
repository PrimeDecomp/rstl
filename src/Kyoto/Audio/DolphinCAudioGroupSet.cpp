#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Audio/CAudioGroupSet.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Audio/CAudioSys.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/Basics/RAssertDolphin.hpp"
#include "Kyoto/CARAMManager.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"

#include "dolphin/os.h"
#include "musyx/musyx.h"
#include "musyx/synthdata.h"
#include "rstl/RstlVersions.h"
#include "rstl/StringExtras.hpp"
#include "rstl/auto_ptr.hpp"
#include "rstl/string.hpp"

#include "string.h"

#if defined(TARGET_PC)
#include "Metaforce/Audio.hpp"
#include "Metaforce/Common.hpp"

namespace {
constexpr borealis::Log Log{"CAudioGroupSet"};
}
#endif

#if !RSTL_ECHOES || RSTL_ECHOES_GC
bool CAudioGrpSetLoc::sInSinglePlayer;
#endif
static uchar* sUploadBuffer;

static void* UploadCallback(u32 offset, u32 bytes) {
  memcpy(sUploadBuffer, reinterpret_cast< void* >(offset), bytes);
  DCFlushRange(sUploadBuffer, bytes);
  return sUploadBuffer;
}

#if RSTL_PRIME1
CAudioGroupSet::CAudioGroupSet(const TLockedToken< CAudioGrpSetLoc >& group)
: mBaseDir(group->GetBaseDirName()), mGroupSetName(group->GetGroupSetName()), mGroupSetTok(group) {}
#endif

CAudioGroupSet::~CAudioGroupSet() {}

void CAudioGroupSet::Reload() {}

#if RSTL_PRIME1
void CAudioGroupSet::FreeSampleBuffer() { mGroupSetTok.data()->FreeSampleBuffer(); }
#endif

#if !RSTL_PRIME1
static inline void FreeSampleAram(const void*& allocation) {
#if !defined(TARGET_PC)
  CARAMManager::Free(allocation, 1);
  allocation = CARAMManager::GetInvalidAlloc();
#endif
}

RSTL_PRIME1_CONST CFactoryFnReturn FAudioGroupSetLocDataFactory(const SObjectTag& tag,
                                                                const rstl::auto_ptr< uchar >& data,
                                                                int length,
                                                                const CVParamTransfer& xfer) {
  return rs_new CAudioGrpSetLoc(data, length);
}
#endif

CAudioGrpSetLoc::CAudioGrpSetLoc(const rstl::auto_ptr< uchar >& data, int length)
#if RSTL_PRIME1
: mData(data.release())
, mAramSize(0)
, mPool(nullptr)
, mProject(nullptr)
, mSampleDir(nullptr)
, mSamples(nullptr) {
#if defined(TARGET_PC)
  metaforce::AudioGroupView view;
  REQUIRE(length >= 0 && metaforce::ReadAudioGroup({mData.get(), size_t(length)}, view),
          "Invalid AGSC wrapper ({} bytes)", length);
  SND_PC_ASSET_ERROR error{};
  REQUIRE(sndPCValidateGroup(&view.assets, &error), "Invalid AGSC {} at {}+{}: {}", view.name,
          error.section ? error.section : "", error.offset, error.reason ? error.reason : "");
  mBaseDirName = rstl::string(view.baseDirectory.data(), view.baseDirectory.size());
  mGroupSetName = rstl::string(view.name.data(), view.name.size());
  const size_t poolSize = (view.assets.pool.size + 3) & ~size_t(3);
  const size_t projectSize = (view.assets.project.size + 3) & ~size_t(3);
  mGroupData = rstl::auto_ptr< uchar >(static_cast< uchar* >(CMemory::Alloc(
      poolSize + projectSize + view.assets.directory.size, IAllocator::kHI_RoundUpLen)));
  mPool = mGroupData.get();
  mProject = mPool + poolSize;
  mSampleDir = mProject + projectSize;
  memcpy(mPool, view.assets.pool.data, view.assets.pool.size);
  memcpy(mProject, view.assets.project.data, view.assets.project.size);
  memcpy(mSampleDir, view.assets.directory.data, view.assets.directory.size);
  mSamples = const_cast< uchar* >(static_cast< const uchar* >(view.assets.samples.data));
  mAramSize = view.assets.samples.size;
#else
  uint readPosition;
#if RSTL_VERSION >= RSTL_GM8P_00
  uint poolSize;
  {
    CMemoryInStream in(data.get(), length);
    mBaseDirName = rstl::string(in);
    mGroupSetName = rstl::string(in);
    poolSize = in.Get< uint >();
    readPosition = in.GetReadPosition();
  }
#else
  const uint poolSize = ReadHeader(data.get(), length, readPosition);
#endif
  if (CAudioSys::GetVerbose()) {
    RS_DEBUGGER_PRINT("Group: %s, Pool Size: %d\n", mGroupSetName.data(), poolSize);
  }

  uint projectSize;
  const uint projectOffset = readPosition + poolSize;
  projectSize = BE_SWAP(*reinterpret_cast< uint* >(data.get() + projectOffset));
  if (CAudioSys::GetVerbose()) {
    RS_DEBUGGER_PRINT("Group: %s, Project Size: %d\n", mGroupSetName.data(), projectSize);
  }

  const uint sampOffset = 4 + projectOffset + projectSize;
  const uint sampSize = BE_SWAP(*reinterpret_cast< uint* >(data.get() + sampOffset));
  if (CAudioSys::GetVerbose()) {
    RS_DEBUGGER_PRINT("Group: %s, Sample Size: %d\n", mGroupSetName.data(), sampSize);
  }
  mAramSize = sampSize;

  uint sdirSize;
  const uint sdirOffset = 4 + sampOffset + sampSize;
  sdirSize = BE_SWAP(*reinterpret_cast< uint* >(data.get() + sdirOffset));
  if (CAudioSys::GetVerbose()) {
    RS_DEBUGGER_PRINT("Group: %s, Sample Directory Size: %d\n", mGroupSetName.data(), sdirSize);
  }

  mGroupData = rstl::auto_ptr< uchar >(static_cast< uchar* >(
      CMemory::Alloc(poolSize + projectSize + sdirSize + 8, IAllocator::kHI_RoundUpLen)));
  uchar* ptr = mData.get();
  mPool = mGroupData.get();
  memcpy(mPool, ptr + readPosition, poolSize);

  uint roundedPoolSize = ((poolSize + 3) & ~3);
  mProject = mGroupData.get() + roundedPoolSize;
  memcpy(mProject, ptr + (projectOffset + 4), projectSize);

  uint roundedProjectSize = ((projectSize + 3) & ~3);
  roundedProjectSize = roundedPoolSize + roundedProjectSize;
  mSampleDir = mGroupData.get() + roundedProjectSize;
  memcpy(mSampleDir, ptr + (sdirOffset + 4), sdirSize);
  mSamples = &ptr[sampOffset + 4];
#endif
}

#else
: mStackId(-2), mAramAlloc(CARAMManager::GetInvalidAlloc()) {
  CMemoryInStream in(data.get(), length);
  if (in.ReadInt32() <= 1) {
    rstl::string name(in);
    const uint groupId = static_cast< ushort >(in.ReadUint16());
    const int poolSize = in.ReadInt32();
    const int projectSize = in.ReadInt32();
    const int sampleDirSize = in.ReadInt32();
    const int sampleSize = in.ReadInt32();

    mPool = IS_TARGET_PC && poolSize == 0 ? nullptr : rs_new uchar[poolSize];
    in.ReadBytes(mPool.get(), poolSize);
    mProject = rs_new uchar[projectSize];
    in.ReadBytes(mProject.get(), projectSize);
    mSampleDir = rs_new uchar[sampleDirSize];
    in.ReadBytes(mSampleDir.get(), sampleDirSize);

    uchar* samples = data.get() + in.GetReadPosition();
    const int alignedSize = IS_TARGET_PC ? 0 : (sampleSize + 31) & ~31;
#if defined(TARGET_PC)
    const metaforce::AudioLockGuard lock;
    if (!sndIsInstalled()) {
      return;
    }
#else
    mAramAlloc = CARAMManager::Alloc(alignedSize, 1);
    if (mAramAlloc == CARAMManager::GetInvalidAlloc()) {
      return;
    }
#endif

    mStackBuffer = rs_new uchar[sndStackGetSize()];
    const u32 aramBase = IF_TARGET_PC_OR(0, reinterpret_cast< u32 >(mAramAlloc));
    mStackId = sndStackAdd(mStackBuffer.get(), aramBase, alignedSize);
    if (mStackId == -1) {
      FreeSampleAram(mAramAlloc);
      return;
    }

#if !defined(TARGET_PC)
    uchar uploadBuffer[0x1000 + 31];
    sUploadBuffer = reinterpret_cast< uchar* >(reinterpret_cast< uint >(uploadBuffer + 31) & ~31);
    sndSetSampleDataUploadCallback(UploadCallback, 0x1000);
#endif
    if (!sndStackSetCurrent(mStackId)) {
      if (IS_TARGET_PC) {
        sndStackRemove(mStackId);
        mStackId = -2;
      }
      FreeSampleAram(mAramAlloc);
      return;
    }

    if (!sndPushGroup(mProject.get(), groupId, samples, mSampleDir.get(), mPool.get())) {
      FreeSampleAram(mAramAlloc);
      sndStackRemove(mStackId);
      sndStackSetCurrent(-2);
      mStackId = -2;
      return;
    }

    IF_NOT_TARGET_PC(sndSetSampleDataUploadCallback(nullptr, 0));
    sndStackSetCurrent(-2);

#if !defined(TARGET_PC)
    if (sInSinglePlayer) {
      if (CStringExtras::IndexOfSubstring(name, rstl::string_l("_MP")) != -1 ||
          CStringExtras::IndexOfSubstring(name, rstl::string_l("Multiplayer")) != -1) {
#ifdef __MWERKS__
        char* str = static_cast< char* >(__alloca(name.size() + 1));
#else
        char* str = static_cast< char* >(__builtin_alloca(name.size() + 1));
#endif
        strcpy(str, name.data());
        rs_reallyfatal_printf("Multi sound %s in single", str);
      }
    }
#endif
  }
}
#endif

#if RSTL_PRIME1
void CAudioGrpSetLoc::FreeSampleBuffer() const {
  mData = nullptr;
  mSamples = nullptr;
}

RSTL_PRIME1_CONST CFactoryFnReturn FAudioGroupSetLocDataFactory(const SObjectTag& tag,
                                                                const rstl::auto_ptr< uchar >& data,
                                                                int length,
                                                                const CVParamTransfer& xfer) {
  return rs_new CAudioGrpSetLoc(data, length);
}
#endif

#if !RSTL_PRIME1
CAudioGrpSetLoc::~CAudioGrpSetLoc() {
  IF_TARGET_PC(const metaforce::AudioLockGuard lock);
  if (mStackId != -2 && mStackId != -1 && (!(IS_TARGET_PC || NONMATCHING) || sndIsInstalled())) {
    if (sndStackSetCurrent(mStackId) || !IS_TARGET_PC) {
      sndPopGroup();
      sndStackRemove(mStackId);
      sndStackSetCurrent(-2);
    }
  }
#if !defined(TARGET_PC)
  if (mAramAlloc != CARAMManager::GetInvalidAlloc()) {
    CARAMManager::Free(mAramAlloc, 1);
  }
#endif
}
#endif
