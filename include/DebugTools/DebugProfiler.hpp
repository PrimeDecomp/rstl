#ifndef _DEBUGTOOLS_DEBUGPROFILER
#define _DEBUGTOOLS_DEBUGPROFILER

#include "Kyoto/Alloc/CMemory.hpp"
#include "rstl/string.hpp"
#include "rstl/vector.hpp"

#include <dolphin/os.h>
#include <stdio.h>

enum {
  kProfileGroup = 0x47525550,
  kProfileFrame = 0x46524d45,
  kProfileEndGroup = 0x454e4447,
  kMaxStackFrames = 96
};

struct SProfileStackFrame {
  SProfileStackFrame* mBackChain;
  uint mReturnAddress;
};

// The map retains SProfileInfo; these field names and the bounded buffer are reconstructed.
struct SProfileInfo {
  SProfileInfo();
  void Initialize(int stackDepth, int bufferBytes, int samplesPerSecond);
  bool Allocate();
  void Shutdown();
  bool BeginGroup(const char* name);
  void EndGroup();
  void BeginFrame(int mode, bool paused);
  void StartAlarm();
  void EndAlarm();
  void DumpToConsole();
  void FormatStatus(char* text) const;
  void Reset();
  static void AlarmHandler(OSAlarm*, OSContext* context);
  bool HasRoom(int words) const { return words <= mCapacity - mCount; }
  void Append(uint word) { mBuffer[mCount++] = word; }

  OSAlarm mAlarm;
  uint* mBuffer;
  int mCapacity;
  int mCount;
  int mSamplesPerSecond;
  int mMode;
  int mGroup;
  int mFrameStart;
  uint mFrames;
  uint mSamples;
  uint mStopAddress;
  bool mRunning;
  bool mPaused;
  bool mFull;
  OSTime mStartTime;
  OSTime mFrameTicks;
  OSTime mTotalTicks;
  rstl::vector< rstl::string > mGroups;
};

inline SProfileInfo::SProfileInfo()
: mBuffer(nullptr), mCapacity(0), mSamplesPerSecond(0), mStopAddress(0) {
  OSCreateAlarm(&mAlarm);
  Reset();
}

inline void SProfileInfo::Reset() {
  const bool interrupts = OSDisableInterrupts();
  OSCancelAlarm(&mAlarm);
  mCount = 0;
  mMode = 0;
  mGroup = -1;
  mFrameStart = 0;
  mFrames = 0;
  mSamples = 0;
  mRunning = false;
  mPaused = false;
  mFull = false;
  mStartTime = 0;
  mFrameTicks = 0;
  mTotalTicks = 0;
  OSRestoreInterrupts(interrupts);
  mGroups.clear();
}

inline SProfileInfo& ProfileInfo() {
  static SProfileInfo info;
  return info;
}

inline bool ValidProfileFrame(const SProfileStackFrame* frame, const OSThread* thread) {
  const uint address = reinterpret_cast< uint >(frame);
  return thread != nullptr && (address & 3) == 0 &&
         address >= reinterpret_cast< uint >(thread->stackEnd) &&
         address < reinterpret_cast< uint >(thread->stackBase) &&
         reinterpret_cast< uint >(thread->stackBase) - address >= sizeof(SProfileStackFrame);
}

inline void SProfileInfo::AlarmHandler(OSAlarm*, OSContext* context) {
  SProfileInfo& info = ProfileInfo();
  if (!info.mRunning || context == nullptr)
    return;
  // Leave room to close the current group and frame even when the sampling buffer fills.
  if (!info.HasRoom(kMaxStackFrames + 4)) {
    info.mFull = true;
    OSCancelAlarm(&info.mAlarm);
    return;
  }

  const OSThread* thread = OSGetCurrentThread();
  const SProfileStackFrame* frame = reinterpret_cast< const SProfileStackFrame* >(context->gpr[1]);
  for (int skipped = 0; skipped < 3 && ValidProfileFrame(frame, thread); ++skipped) {
    if (skipped != 0 && frame->mReturnAddress > 0x80003100 && frame->mReturnAddress < 0x81800000)
      break;
    const SProfileStackFrame* next = frame->mBackChain;
    if (reinterpret_cast< uint >(next) <= reinterpret_cast< uint >(frame)) {
      frame = nullptr;
      break;
    }
    frame = next;
  }

  const int record = info.mCount;
  info.Append(0);
  info.Append(context->lr);
  int depth = 1;
  // Bound traversal separately from recorded depth: repeated LR values must not loop forever.
  for (int walked = 0;
       walked < kMaxStackFrames && depth < kMaxStackFrames && ValidProfileFrame(frame, thread);
       ++walked) {
    uint address = frame->mReturnAddress;
    if (address == info.mStopAddress)
      break;
    if (address < 0x80000000)
      address += 0x80000000;
    if (address != context->lr) {
      info.Append(address);
      ++depth;
    }
    const SProfileStackFrame* next = frame->mBackChain;
    if (reinterpret_cast< uint >(next) <= reinterpret_cast< uint >(frame))
      break;
    frame = next;
  }
  info.mBuffer[record] = depth;
  ++info.mSamples;
}

inline void SProfileInfo::Initialize(int stackDepth, int bufferBytes, int samplesPerSecond) {
  Reset();
  mCapacity = bufferBytes >= 1024 ? bufferBytes / 4 : 256;
  mSamplesPerSecond = samplesPerSecond > 0 ? samplesPerSecond : 2000;
  mStopAddress = 0;
  const OSThread* thread = OSGetCurrentThread();
  const SProfileStackFrame* frame =
      reinterpret_cast< const SProfileStackFrame* >(OSGetStackPointer());
  for (int i = 0; i < stackDepth && i < kMaxStackFrames && ValidProfileFrame(frame, thread); ++i) {
    const SProfileStackFrame* next = frame->mBackChain;
    if (reinterpret_cast< uint >(next) <= reinterpret_cast< uint >(frame)) {
      frame = nullptr;
      break;
    }
    frame = next;
  }
  if (ValidProfileFrame(frame, thread))
    mStopAddress = frame->mReturnAddress;
}

inline bool SProfileInfo::Allocate() {
  if (mBuffer)
    return true;
  mBuffer = rs_new uint[mCapacity];
  if (!mBuffer)
    return false;
  CMemory::OffsetFakeStatics(mCapacity * 4);
  OSReport("Profiler: %d samples/sec, %d bytes\n", mSamplesPerSecond, mCapacity * 4);
  return true;
}

inline void SProfileInfo::Shutdown() {
  Reset();
  if (mBuffer) {
    CMemory::OffsetFakeStatics(-mCapacity * 4);
    delete[] mBuffer;
    mBuffer = nullptr;
  }
}

inline void SProfileInfo::StartAlarm() {
  if (mRunning || mFull)
    return;
  mStartTime = OSGetTime();
  mRunning = true;
  OSTime period = OS_TIMER_CLOCK / mSamplesPerSecond;
  if (period < 1)
    period = 1;
  OSSetPeriodicAlarm(&mAlarm, mStartTime, period, SProfileInfo::AlarmHandler);
}

inline void SProfileInfo::EndAlarm() {
  if (!mRunning)
    return;
  OSCancelAlarm(&mAlarm);
  const OSTime elapsed = OSGetTime() - mStartTime;
  mFrameTicks += elapsed;
  mTotalTicks += elapsed;
  mRunning = false;
}

inline bool SProfileInfo::BeginGroup(const char* name) {
  if (!mBuffer || mMode == 0 || mPaused || mFull || mGroup != -1)
    return false;
  int group = 0;
  for (; group < mGroups.size(); ++group)
    if (mGroups[group] == name)
      break;
  if (group == mGroups.size()) {
    if (mGroups.size() == mGroups.capacity())
      mGroups.reserve(mGroups.capacity() != 0 ? mGroups.capacity() * 2 : 4);
    mGroups.push_back(rstl::string(name));
  }

  const bool interrupts = OSDisableInterrupts();
  if (HasRoom(5)) {
    Append(kProfileGroup);
    Append(group + 1);
    mGroup = group;
    if (mMode == 1)
      StartAlarm();
  } else {
    mFull = true;
  }
  OSRestoreInterrupts(interrupts);
  return mGroup != -1;
}

inline void SProfileInfo::EndGroup() {
  if (mGroup == -1)
    return;
  const bool interrupts = OSDisableInterrupts();
  EndAlarm();
  if (HasRoom(1))
    Append(kProfileEndGroup);
  mGroup = -1;
  OSRestoreInterrupts(interrupts);
}

inline void SProfileInfo::BeginFrame(int mode, bool paused) {
  if (!mBuffer)
    return;
  const bool interrupts = OSDisableInterrupts();
  EndAlarm();
  if (mCount != mFrameStart && HasRoom(2)) {
    Append(kProfileFrame);
    Append(OSTicksToMicroseconds(mFrameTicks));
    ++mFrames;
  }
  mFrameStart = mCount;
  mFrameTicks = 0;
  mMode = mode;
  mPaused = paused;
  OSRestoreInterrupts(interrupts);
}

inline void SProfileInfo::FormatStatus(char* text) const {
  sprintf(text, "Profiler: %u samples, %u frames, %d/%d KiB%s", mSamples, mFrames, mCount / 256,
          mCapacity / 256, mFull ? " FULL - Save to reset" : "");
}

inline void SProfileInfo::DumpToConsole() {
  const bool interrupts = OSDisableInterrupts();
  EndAlarm();
  OSRestoreInterrupts(interrupts);
  OSReport("PROFILE_BEGIN 1 %d %u %u %d %d\n", mSamplesPerSecond, mFrames, mSamples, mCount,
           mGroups.size());
  const rstl::vector< rstl::string >& groups = mGroups;
  for (int i = 0; i < groups.size(); ++i)
    OSReport("PROFILE_GROUP %d %s\n", i + 1, groups[i].data());
  for (int i = 0; i < mCount; i += 8) {
    char line[96];
    int length = sprintf(line, "PROFILE_WORDS");
    for (int j = i; j < i + 8 && j < mCount; ++j)
      length += sprintf(line + length, " %08x", mBuffer[j]);
    OSReport("%s\n", line);
  }
  OSReport("PROFILE_END\n");
  Reset();
}

#endif
