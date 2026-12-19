#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CSegStatementSet.hpp"
#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Animation/CSegIdList.hpp"
#include "Kyoto/Animation/CSegStatement.hpp"

#include "dolphin/os/OSCache.h"

namespace {
const int kSegmentCount = RSTL_KYOTO_SEGMENT_COUNT;
const int kCacheSlotCount = RSTL_KYOTO_SEGMENT_SLOT_COUNT;
enum { kSegmentSetSize = kSegmentCount * sizeof(CSegStatement) };
volatile int sFreeSegments = (1 << kCacheSlotCount) - 1;

inline void* AllocateSegment() {
  LCQueueWait(0);
  const int freeMask = sFreeSegments;
  if (freeMask) {
    for (__REGISTER uint i = 0; i < kCacheSlotCount; ++i) {
      const uint bit = 1 << i;
      if (freeMask & bit) {
        int mask = sFreeSegments;
        mask ^= bit;
        sFreeSegments = mask;

        __REGISTER uint offset;
        __REGISTER char* base;
#ifdef __MWERKS__
        asm {
          mulli offset, i, kSegmentSetSize
          lis base, LC_BASE_PREFIX
        }
#else
        offset = i * kSegmentSetSize;
        base = static_cast< char* >(LCGetBase());
#endif
        return base + offset;
      }
    }
  }
  return CMemory::Alloc(kSegmentSetSize, IAllocator::kHI_None, IAllocator::kSC_Unk1,
                        IAllocator::kTP_Heap, rs_callstack_line(213));
}

inline void FreeSegment(CSegStatement* seg) {
#ifdef __MWERKS__
  __REGISTER char* base;
  asm { lis base, LC_BASE_PREFIX }
#else
  char* base = static_cast< char* >(LCGetBase());
#endif
  char* ptr = reinterpret_cast< char* >(seg);
  if (ptr >= base && ptr < base + kCacheSlotCount * kSegmentSetSize) {
    int index = (ptr - base) / kSegmentSetSize;
    sFreeSegments |= 1 << index;
  } else {
    CMemory::Free(seg);
  }
}
} // namespace

CSegStatementSet::CSegStatementSet(void* storage)
: mSegData(static_cast< CSegStatement* >(storage)) {
  for (int i = 0; i < kSegmentCount; ++i) {
#if RSTL_PRIME1
    new (&mSegData[i]) CSegStatement;
#else
    new (&mSegData[static_cast< uint >(i)]) CSegStatement;
#endif
  }
}

void CSegStatementSet::Add(const CSegIdList& list, const CCharLayoutInfo& info,
                           const CSegStatementSet& set, float weight) {
  const int count = list.size();
  for (int i = 0; i < count; ++i) {
    const CSegId& id = list[i];
    CSegStatement result;
    const CSegStatement& prior = GetData(id);
    const CSegStatement& other = set.GetData(id);
    result.Set(prior.Orientation() *
               CQuaternion::Slerp(CQuaternion::NoRotation(), other.Orientation(), weight));
    if (other.OffsetValid() && prior.OffsetValid()) {
      result.Set(prior.Offset() + (other.Offset() - info.GetFromParentUnrotated(id)) * weight);
    }
    Set(id, result);
  }
}

CStackSegStatementSet::CStackSegStatementSet() : CSegStatementSet(AllocateSegment()) {}

CStackSegStatementSet::~CStackSegStatementSet() { FreeSegment(mSegData); }

