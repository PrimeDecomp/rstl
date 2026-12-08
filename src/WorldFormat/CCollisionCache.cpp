#include "WorldFormat/CCollisionCache.hpp"

#include "rstl/RstlVersions.h"

#include "Kyoto/Math/CTransform4f.hpp"
#include "Kyoto/Math/CloseEnough.hpp"
#include "WorldFormat/CCollisionPrimitiveData.hpp"
#include "rstl/locked_cache_allocator_impl.hpp"
#include <string.h>

namespace {
// How many words a pointer occupies in the halfword stream.
const int kPointerWords = sizeof(void*) / sizeof(ushort);

// Guessed names for the shared stream helpers.
// Packed halfwords have no destructors; do not zero-fill the retained payload.
inline void Truncate(rstl::vector< ushort, rstl::locked_cache_allocator >& data, int size) {
  if (size > data.size()) {
    data.reserve(size);
  }
  data.mCount = size;
}

#ifdef TARGET_PC
// Geometry commands contain packed values that can start on any halfword.
template < typename T >
inline void PushWord(rstl::vector< ushort, rstl::locked_cache_allocator >& data, const T& value) {
  const int offset = data.size();
  data.resize_uninitialized(offset + sizeof(T) / sizeof(ushort));
  memcpy(data.data() + offset, &value, sizeof(T));
}

inline int AlignTriangleOffset(int offset) {
  const int alignment = alignof(SCachedCollisionSlot) / sizeof(ushort);
  return (offset + alignment - 1) & ~(alignment - 1);
}
#else
inline void PushWord(rstl::vector< ushort, rstl::locked_cache_allocator >& data, const uint& word) {
  data.push_back_unsafe(0);
  data.push_back_unsafe(0);
  *reinterpret_cast< uint* >(&data[data.size() - 2]) = word;
}

inline void PushWord(rstl::vector< ushort, rstl::locked_cache_allocator >& data,
                     const void* const& word) {
  if (kPointerWords == 2) {
    PushWord(data, *reinterpret_cast< const uint* >(&word));
  } else {
    for (int i = 0; i < kPointerWords; ++i) {
      data.push_back_unsafe(0);
    }
    *reinterpret_cast< uintptr_t* >(&data[data.size() - kPointerWords]) = reinterpret_cast<uintptr_t>(word);
  }
}
#endif

// Reconstructed command names for the native halfword stream.
enum ECacheCommand {
  kCC_Padding = 0xfff0,
  kCC_NoObject = 0xfff1,
  kCC_Object = 0xfff2,
  kCC_NoTransform = 0xfff3,
  kCC_Transform = 0xfff4,
  kCC_Geometry = 0xfff5,
  kCC_Material = 0xfff6,
  kCC_NoMaterial = 0xfff7,
  kCC_Invalid = 0xffff // The reader's jump table spans the whole 0xfff0-0xffff range.
};
} // namespace

namespace rstl {
template void locked_cache_allocator::allocate< ushort >(ushort*& out, int size);
}

void CCollisionCacheIterator::Reset() {
  mObjectId = -1;
  mTransform = 0;
  mGeometry = 0;
  mMaterialFlags = 0;
  mLeafExhausted = true;
  mLeafStatusZero = false;
  mLeafBounds = 0;
  mOffset = 0;
  mTrianglesRemaining = 0;
  mLeavesRemaining = 0;
  mLeafTriangleCount = 0;
  mLeafStatus = 0;
}

bool CCollisionCacheIterator::MatchesGeometry(ushort id, const CCollisionPrimitiveData* geometry,
                                              CTransform4f transform, u64 flags) {
  if (mObjectId != id)
    return false;
  if (geometry != mGeometry)
    return false;
  if (flags != mMaterialFlags)
    return false;
  ConstMtxPtr current = transform.GetCStyleMatrix();
  for (int i = 0; i < 4; ++i) {
    ConstMtxPtr cached = mTransform->GetCStyleMatrix();
    if (!close_enough(CVector3f(current[0][i], current[1][i], current[2][i]),
                      CVector3f(cached[0][i], cached[1][i], cached[2][i]), 0.0001f)) {
      return false;
    }
  }
  return true;
}

CCollisionCacheIterator::CCollisionCacheIterator(CCollisionCache& cache) {
  Reset();
  mEnd = cache.mData.size();
  if (cache.mGeometryRevision != CollisionPrimitiveDataCache::gGeometryRevision) {
    CCollisionCacheIterator iterator;
    uint id;
    while ((id = cache.SkipGeometry(iterator)) != uint(-1)) {
      if (ushort(id >> 16) != CollisionPrimitiveDataCache::GetGeneration(ushort(id))) {
        cache.RemoveGeometry(iterator);
        mEnd = cache.mData.size();
      }
    }
    cache.mGeometryRevision = CollisionPrimitiveDataCache::gGeometryRevision;
  }
  if (cache.GetNumTriangles() != 0) {
    cache.ReadGeometry(*this);
    cache.ReadLeaf(*this);
    --mLeavesRemaining;
  }
}

CCollisionCacheIterator::CCollisionCacheIterator() {
  Reset();
  mEnd = 0;
  mGeometryTriangleCount = 0;
}

CCollisionCache::CCollisionCache(const CAABox& bounds, EGeometryMode dynamicGeometryMode,
                                 EStorageMode storageMode, ushort ownerId)
: mBounds(bounds)
, mData(rstl::vector< ushort, rstl::locked_cache_allocator >(rstl::locked_cache_allocator(
      storageMode == kSM_PreferHeap ? rstl::locked_cache_allocator::kM_HeapOnly
                                    : rstl::locked_cache_allocator::kM_CacheThenHeap)))
, mMetadataWords(0)
, mGeometryMode(dynamicGeometryMode)
, mStorageMode(storageMode)
, mOwnerId(ownerId)
, mGeometryRevision(CollisionPrimitiveDataCache::gGeometryRevision) {
  mData.reserve(storageMode == kSM_PreferHeap            ? 0x400
                : storageMode == kSM_LockedCacheThenHeap ? 0x1000
                                                         : 0x800);
}

void CCollisionCache::SetBounds(const CAABox& bounds) { mBounds = bounds; }

void CCollisionCache::Reset() {
  mData.clear();
  mData = rstl::vector< ushort, rstl::locked_cache_allocator >(rstl::locked_cache_allocator(
      mStorageMode == kSM_PreferHeap ? rstl::locked_cache_allocator::kM_HeapOnly
                                     : rstl::locked_cache_allocator::kM_CacheThenHeap));
  mMetadataWords = 0;
  mData.reserve(mStorageMode == kSM_PreferHeap            ? 0x400
                : mStorageMode == kSM_LockedCacheThenHeap ? 0x1000
                                                          : 0x800);
  mGeometryRevision = CollisionPrimitiveDataCache::gGeometryRevision;
}

void CCollisionCache::ReadLeaf(CCollisionCacheIterator& iterator) {
  iterator.mTrianglesRemaining = mData[iterator.mOffset];
  iterator.mLeafTriangleCount = iterator.mTrianglesRemaining;
  ++iterator.mOffset;
  iterator.mLeafStatus = mData.data() + iterator.mOffset;
  iterator.mLeafStatusZero = *iterator.mLeafStatus == 0;
  ++iterator.mOffset;
  iterator.mLeafBounds = reinterpret_cast< const CAABox* >(mData.data() + iterator.mOffset);
  iterator.mOffset += 12;
#ifdef TARGET_PC
  iterator.mOffset = AlignTriangleOffset(iterator.mOffset);
#endif
  iterator.mLeafExhausted = true;
}

uint CCollisionCache::ReadGeometry(CCollisionCacheIterator& iterator) {
  #define SIZEOF(T) (sizeof(T) / sizeof(*words))

  int commands = 4;
  const ushort* words = mData.data() + iterator.mOffset;
  ushort id = 0;
  ushort generation = 0;
  do {
    const ushort command = *words;
    --commands;
    ++words;
    ++iterator.mOffset;
    switch (command) {
    case kCC_Padding:
    case kCC_Invalid:
      break;
    case kCC_NoObject:
      iterator.mObjectId = -1;
      break;
    case kCC_Object:
      iterator.mObjectId = *words++;
      ++iterator.mOffset;
      break;
    case kCC_NoTransform:
      iterator.mTransform = nullptr;
      break;
    case kCC_Transform:
      iterator.mTransform = reinterpret_cast< CTransform4f const* >(words);
      words += SIZEOF(CTransform4f);
      iterator.mOffset += SIZEOF(CTransform4f);
      break;
    case kCC_Geometry:
#ifdef TARGET_PC
      memcpy(&iterator.mGeometry, words, sizeof(iterator.mGeometry));
#else
      iterator.mGeometry = *reinterpret_cast< CCollisionPrimitiveData const* const* >(words);
#endif
      id = words[kPointerWords];
      generation = words[kPointerWords + 1];
      words += kPointerWords + 2; // the two ids
      iterator.mOffset += kPointerWords + 2;
      break;
    case kCC_Material:
#ifdef TARGET_PC
      memcpy(&iterator.mMaterialFlags, words, sizeof(iterator.mMaterialFlags));
#else
      iterator.mMaterialFlags = *reinterpret_cast< const u64* >(words);
#endif
      words += SIZEOF(u64);
      iterator.mOffset += SIZEOF(u64);
      break;
    case kCC_NoMaterial:
      iterator.mMaterialFlags = 0;
      break;
    }
  } while (commands != 0);
  iterator.mLeavesRemaining = mData[iterator.mOffset];
  ++iterator.mOffset;
  if ((iterator.mOffset & 1) != 0) {
    ++iterator.mOffset;
  }
  return id | (generation << 16);

  #undef SIZEOF
}

uint CCollisionCache::SkipGeometry(CCollisionCacheIterator& iterator) {
  if (iterator.mOffset == mData.size()) {
    return uint(-1);
  }
  iterator.mGeometryTriangleCount = 0;
  iterator.mEnd = iterator.mOffset;
  uint id = ReadGeometry(iterator);
  while (iterator.mLeavesRemaining != 0) {
    ReadLeaf(iterator);
    iterator.mGeometryTriangleCount += iterator.mTrianglesRemaining;
    iterator.mOffset +=
        iterator.mTrianglesRemaining * (sizeof(SCachedCollisionSlot) / sizeof(ushort));
    iterator.mTrianglesRemaining = 0;
    --iterator.mLeavesRemaining;
  }
  return id;
}

void CCollisionCache::RemoveGeometry(CCollisionCacheIterator& iterator) {
  uint removed = iterator.mOffset - iterator.mEnd;
  uint remaining = (mData.size() - iterator.mOffset) * sizeof(ushort);
  if (remaining != 0) {
#ifdef TARGET_PC
    memmove(&mData[iterator.mEnd], &mData[iterator.mOffset], remaining);
#else
    memcpy(&mData[iterator.mEnd], &mData[iterator.mOffset], remaining);
#endif
  }
  Truncate(mData, mData.size() - removed);
  mMetadataWords -=
      removed - iterator.mGeometryTriangleCount * (sizeof(SCachedCollisionSlot) / sizeof(ushort));
  iterator.mOffset = iterator.mEnd;
  iterator.mObjectId = -1;
  iterator.mTransform = nullptr;
  iterator.mGeometry = nullptr;
  iterator.mMaterialFlags = 0;
  iterator.mLeafBounds = nullptr;
  iterator.mTrianglesRemaining = 0;
  iterator.mLeavesRemaining = 0;
  iterator.mLeafExhausted = true;
}

CCollisionCacheWriter::CCollisionCacheWriter(CCollisionCache& cache)
: mCache(cache)
, mGeometryStart(0)
, mLeafStart(0)
, mLeafCount(0)
, mTriangleCount(0)
, mLeafBounds(0) {}

CCollisionCacheWriter::~CCollisionCacheWriter() { FinishLeaf(); }

inline void CCollisionCacheWriter::ReserveWords(int count) {
  count += mCache.mData.size();
  if (mCache.mData.capacity() < count) {
    uintptr_t oldAddress = reinterpret_cast< uintptr_t >(mCache.mData.data());
    int capacity = mCache.mData.capacity() * 2;
    mCache.mData.reserve(capacity > count ? capacity : count * 2);
    // Translate packed cursors as addresses, including the initial null cursors.
    // Integer subtraction avoids subtracting pointers to different allocations.
    intptr_t delta = intptr_t(reinterpret_cast< uintptr_t >(mCache.mData.data()) - oldAddress) /
                     intptr_t(sizeof(ushort));
    mLeafCount = reinterpret_cast< ushort* >(reinterpret_cast< uintptr_t >(mLeafCount) +
                                             delta * sizeof(ushort));
    mTriangleCount = reinterpret_cast< ushort* >(reinterpret_cast< uintptr_t >(mTriangleCount) +
                                                 delta * sizeof(ushort));
    mLeafBounds = reinterpret_cast< CAABox* >(reinterpret_cast< uintptr_t >(mLeafBounds) +
                                              delta * sizeof(ushort));
  }
}

void CCollisionCacheWriter::BeginGeometry(const CCollisionPrimitiveData& geometry,
                                          const CTransform4f* transform, ushort id, u64 flags) {
  FinishLeaf();
  mGeometryStart = mCache.mData.size();
  ReserveWords(38 + kPointerWords);
  mCache.mData.push_back_unsafe(kCC_Geometry);
  const CCollisionPrimitiveData* const& geometryPointer = &geometry;
  PushWord(mCache.mData, geometryPointer);
  const CCollisionPrimitiveData* primitive = geometryPointer;
  const ushort cacheId = primitive->GetCacheId();
  mCache.mData.push_back_unsafe(cacheId);
  mCache.mData.push_back_unsafe(CollisionPrimitiveDataCache::GetGeneration(cacheId));
  mCache.mMetadataWords += 3 + kPointerWords;
  if (transform != 0) {
    if ((mCache.mData.size() & 1) == 0) {
      mCache.mData.push_back_unsafe(kCC_Padding);
      ++mCache.mMetadataWords;
    }
    mCache.mData.push_back_unsafe(kCC_Transform);
#ifdef TARGET_PC
    PushWord(mCache.mData, *transform);
#else
    const uint* words = reinterpret_cast< const uint* >(transform);
    for (int i = 0; i < 12; ++i) {
      PushWord(mCache.mData, words[i]);
    }
#endif
    mCache.mMetadataWords += 25;
  } else {
    mCache.mData.push_back_unsafe(kCC_NoTransform);
    ++mCache.mMetadataWords;
  }
  if (id != 0xffff) {
    mCache.mData.push_back_unsafe(kCC_Object);
    mCache.mData.push_back_unsafe(id);
    mCache.mMetadataWords += 2;
  } else {
    mCache.mData.push_back_unsafe(kCC_NoObject);
    ++mCache.mMetadataWords;
  }
  if (flags != 0) {
    mCache.mData.push_back_unsafe(kCC_Material);
#ifdef TARGET_PC
    PushWord(mCache.mData, flags);
#else
    const uint* flagWords = reinterpret_cast< const uint* >(&flags);
    PushWord(mCache.mData, flagWords[0]);
    PushWord(mCache.mData, flagWords[1]);
#endif
    mCache.mMetadataWords += 5;
  } else {
    mCache.mData.push_back_unsafe(kCC_NoMaterial);
    ++mCache.mMetadataWords;
  }
  mCache.mData.push_back_unsafe(0);
  mLeafCount = &mCache.mData[mCache.mData.size() - 1];
  ++mCache.mMetadataWords;
  if ((mCache.mData.size() & 1) != 0) {
    mCache.mData.push_back_unsafe(kCC_Padding);
    ++mCache.mMetadataWords;
  }
  mTriangleCount = 0;
  mLeafBounds = 0;
  BeginLeaf(CAABox::MakeMaxInvertedBox());
}

void CCollisionCacheWriter::BeginLeaf(const CAABox& bounds) {
  if (mTriangleCount != 0 && *mTriangleCount == 0) {
    *mLeafBounds = bounds;
    return;
  }
  mLeafStart = mCache.mData.size();
  ++*mLeafCount;
#ifdef TARGET_PC
  const int triangleOffset = AlignTriangleOffset(mLeafStart + 14);
  ReserveWords(triangleOffset - mLeafStart);
#else
  ReserveWords(14);
#endif
  mCache.mData.push_back_unsafe(0);
  mTriangleCount = &mCache.mData[mCache.mData.size() - 1];
  ++mCache.mMetadataWords;
  mCache.mData.push_back_unsafe(0);
  ++mCache.mMetadataWords;
  mLeafBounds = reinterpret_cast< CAABox* >(mCache.mData.data() + mCache.mData.size());
#ifdef TARGET_PC
  PushWord(mCache.mData, bounds);
#else
  const uint* words = reinterpret_cast< const uint* >(&bounds);
  for (int i = 0; i < 6; ++i) {
    PushWord(mCache.mData, words[i]);
  }
#endif
  mCache.mMetadataWords += 12;
#ifdef TARGET_PC
  while (mCache.mData.size() < triangleOffset) {
    mCache.mData.push_back_unsafe(kCC_Padding);
    ++mCache.mMetadataWords;
  }
#endif
}

void CCollisionCacheWriter::FinishLeaf() {
  if (mTriangleCount != 0 && *mTriangleCount == 0) {
    mTriangleCount = 0;
    mLeafBounds = 0;
    --*mLeafCount;
    mCache.mMetadataWords -= mCache.mData.size() - mLeafStart;
    Truncate(mCache.mData, mLeafStart);
    if (*mLeafCount == 0) {
      mLeafCount = 0;
      mCache.mMetadataWords -= mCache.mData.size() - mGeometryStart;
      Truncate(mCache.mData, mGeometryStart);
    }
  }
}
