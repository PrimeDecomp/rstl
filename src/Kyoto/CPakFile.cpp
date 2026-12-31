#define RSTL_INLINE_SWAP
#include "Kyoto/CPakFile.hpp"
#include "rstl/macros.hpp"

#include "stdlib.h"
#undef abs

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/CARAMManager.hpp"
#include "Kyoto/CAssetTypesList.hpp"
#if RSTL_RETAIL_CORRUPTION
#include "Kyoto/CCrc32.hpp"
#endif
#include "Kyoto/CFactoryMgr.hpp"
#include "Kyoto/Math/CMath.hpp"
#include "Kyoto/Platform.h"
#include "Kyoto/Streams/CMemoryInStream.hpp"

#include "rstl/StringExtras.hpp"
#include "rstl/algorithm.hpp"
#include "rstl/math.hpp"
#include "rstl/reserved_vector.hpp"

#include "stdio.h"
#include "string.h"

#if RSTL_PRIME1
#define IF_PRIME1(A, B) A
#else
#define IF_PRIME1(A, B) B
#endif

static inline int round_up_32(int val) { return (val + 31) & ~31; }

#if RSTL_RETAIL_CORRUPTION
static const char skTempDirectory[] = "/tmp/"; // Guessed name

static const char* GetPakHeaderPath(const char* filename) { // Guessed name
  return CBasics::Stringize("%s%08X.pkh", skTempDirectory, CCRC32::CalculateString(filename, -1));
}
#endif

CPakFile::CResInfo::CResInfo(CAssetId id, uint type, uint offset, uint size,
                             uint flags IF_NOT_RSTL_PRIME1(, uint lookaheadAfterResourceSize))
: mId(id) {
#if RSTL_KYOTO_PAK_FILE_CORRUPTION
  const uint typeIndex = CAssetTypesList::GetIndexForFourCC(type);
#else
  const uint typeIndex = CFactoryMgr::FourCCToTypeIdx(type);
#endif
  RS_VERIFY_THROW_DIRECT(
      56, typeIndex != CAssetTypesList::kInvalid, false,
      CBasics::Stringize("Unknown asset type %s in CPakFile::CResInfo::CResInfo.",
                         SObjectTag::Type2Text(type)));
#if RSTL_RETAIL_CORRUPTION
  mData[0] = static_cast< uchar >(typeIndex | (flags != 0 ? 0x40 : 0) | ((offset << 1) & 0x80));
  mData[1] = static_cast< uchar >(offset >> 7);
  mData[2] = static_cast< uchar >(offset >> 15);
  mData[3] = static_cast< uchar >((offset >> 23) | ((size << 1) & 0x80));
  mData[4] = static_cast< uchar >(size >> 7);
  mData[5] = static_cast< uchar >(size >> 15);
  mData[6] = static_cast< uchar >(lookaheadAfterResourceSize >> 6);
#else
  mData[0] = static_cast< uchar >(typeIndex | (flags != 0 ? 0x80 : 0));
  mData[1] = static_cast< uchar >(offset >> 5);
  mData[2] = static_cast< uchar >(offset >> 13);
  mData[3] = static_cast< uchar >((offset >> 21) | ((size << 2) & 0x80));
  mData[4] = static_cast< uchar >(size >> 6);
  mData[5] = static_cast< uchar >(size >> 14);
#if !RSTL_PRIME1
  mData[6] = static_cast< uchar >(lookaheadAfterResourceSize >> 5);
#endif
#endif
  RS_VERIFY_THROW(79, type == GetType(), false,
                  "Asset type out of range in CPakFile::CResInfo::CResInfo.");
  RS_VERIFY_THROW(80, offset == GetOffset(), false,
                  "Offset too large or not 32 byte aligned in CPakFile::CResInfo::CResInfo.");
  RS_VERIFY_THROW(81, size == GetSize(), false,
                  "Size too large or not 32 byte aligned in CPakFile::CResInfo::CResInfo.");
#if !RSTL_PRIME1
  RS_VERIFY_THROW(
      83, lookaheadAfterResourceSize == GetLookaheadAfterResourceSize(), false,
      "Lookahead size too large or not 32 byte aligned in CPakFile::CResInfo::CResInfo.");
#endif
}

#if RSTL_KYOTO_PAK_FILE_CORRUPTION
CPakFile::CResInfo::CResInfo(const CResInfo& other) : mId(other.mId) {
  memcpy(mData, other.mData, sizeof(mData));
}

void CPakFile::CResInfo::operator=(const CResInfo& other) {
  if (&other != this) {
    mId = other.mId;
    memcpy(mData, other.mData, sizeof(mData));
  }
}
#endif

uint CPakFile::CResInfo::GetType() const {
#if RSTL_RETAIL_CORRUPTION
  return CAssetTypesList::GetFourCCForIndex(mData[0] & 0x3f);
#elif RSTL_KYOTO_PAK_FILE_CORRUPTION
  return CAssetTypesList::GetFourCCForIndex(mData[0] & 0x7f);
#else
  return CFactoryMgr::TypeIdxToFourCC(mData[0] & 0x7f);
#endif
}

uint CPakFile::CResInfo::GetOffset() const {
#if RSTL_RETAIL_CORRUPTION
  return (((mData[0] >> 7) | (mData[1] << 1) | (mData[2] << 9) | (mData[3] << 17)) & 0xffffff)
         << 6;
#else
  return ((mData[1] | (mData[2] << 8) | (mData[3] << 16)) & 0x7fffff) << 5;
#endif
}

uint CPakFile::CResInfo::GetSize() const {
#if RSTL_RETAIL_CORRUPTION
  return ((mData[3] >> 7) | (mData[4] << 1) | (mData[5] << 9)) << 6;
#else
  return ((mData[3] >> 7) | (mData[4] << 1) | (mData[5] << 9)) << 5;
#endif
}

bool CPakFile::CResInfo::IsCompressed() const {
#if RSTL_RETAIL_CORRUPTION
  return (mData[0] & 0x40) != 0;
#else
  return (mData[0] & ~0x7f) != 0;
#endif
}

#if !RSTL_PRIME1
uint CPakFile::CResInfo::GetLookaheadAfterResourceSize() const {
#if RSTL_RETAIL_CORRUPTION
  return mData[6] << 6;
#else
  return mData[6] << 5;
#endif
}

void CPakFile::CResInfo::SetLookaheadAfterResourceSize(uint size) {
#if RSTL_RETAIL_CORRUPTION
  mData[6] = static_cast< uchar >(size >> 6);
#else
  mData[6] = static_cast< uchar >(size >> 5);
#endif
  RS_VERIFY_THROW(153, size == GetLookaheadAfterResourceSize(), false,
                  "Lookahead size too large or not 32 byte aligned in "
                  "CPakFile::CResInfo::SetLookaheadAfterResourceSize.");
}
#endif

CPakFile::CPakFile(const rstl::string& filename, bool buildDepList, bool worldPak)
: mFile(filename.data())
, mBuildDepList(buildDepList)
, mAramFile(mFile.IsARAMFile())
, mWorldPak(worldPak)
, mStashedInARAM(false)
, mAsyncLoadPhase(kAP_Warmup)
#if RSTL_RETAIL_CORRUPTION
, mSectionIndex(0)
, mDataOffset(0)
, mResTableCount(0)
#else
, mResTableOffset(0)
, mResTableCount(0)
#if !RSTL_PRIME1
, mFakeStaticSize(0)
#endif
#if !defined(TARGET_PC)
, mpARAMHeader(CARAMManager::GetInvalidAlloc())
#endif
#endif
, mCurrentSeek(-1) {
}

CPakFile::~CPakFile() {
  while (mAsyncLoadPhase != kAP_Loaded) {
    AsyncIdle();
  }
#if !RSTL_RETAIL_CORRUPTION
  CMemory::OffsetFakeStatics(-IF_PRIME1(GetFakeStaticSize(), mFakeStaticSize));
#if !defined(TARGET_PC)
  CARAMManager::Free(mpARAMHeader);
#endif
#endif
}

void CPakFile::AsyncIdle() {
#if RSTL_PRIME1
  if (mAsyncLoadPhase == kAP_Loaded) {
    return;
  }
  if (!mFile.IsARAMFileLoaded()) {
    return;
  }
  if (!mDvdReq.null() && !mDvdReq->IsComplete()) {
    return;
  }

  switch (mAsyncLoadPhase) {
  case kAP_Warmup:
    Warmup();
    break;
  case kAP_InitialHeaderLoad:
    InitialHeaderLoad();
    break;
  case kAP_DataLoad:
    DataLoad();
    break;
  default:
    break;
  }
#else
  if (mAsyncLoadPhase != kAP_Loaded && mFile.IsARAMFileLoaded() &&
      (mDvdReq.null() || mDvdReq->IsComplete())) {
    switch (mAsyncLoadPhase) {
    case kAP_Warmup:
      Warmup();
      break;
    case kAP_InitialHeaderLoad:
      InitialHeaderLoad();
      break;
#if RSTL_RETAIL_CORRUPTION
    case kAP_SectionTableLoad:
      SectionTableLoad();
      break;
#endif
    case kAP_DataLoad:
      DataLoad();
      break;
#if RSTL_RETAIL_CORRUPTION
    case kAP_WriteHeader:
      WriteHeader();
      break;
#endif
    default:
      RS_VERIFY_THROW_DIRECT(228, false, false, "Unknown loading state!");
      break;
    }
  }
#endif
}

void CPakFile::Warmup() {
#if RSTL_RETAIL_CORRUPTION
  mHeaderData.resize(64);
  mDvdReq = rstl::auto_ptr< CDvdRequest >(mFile.AsyncRead(mHeaderData.data(), mHeaderData.size(), 2));
#else
#if RSTL_KYOTO_PAK_FILE_CORRUPTION
  const int length = rstl::min_val< int >(mFile.Length(), 16384);
#else
  const int length = rstl::min_val< int >(mFile.Length(), 8192);
#endif
  mHeaderData.resize(length);
  mDvdReq = rstl::auto_ptr< CDvdRequest >(mFile.SyncRead(&mHeaderData[0], length));
#endif
  mAsyncLoadPhase = kAP_InitialHeaderLoad;
}

void CPakFile::InitialHeaderLoad() {
  CMemoryInStream in(mHeaderData.data(), mHeaderData.size());
  mDvdReq = rstl::auto_ptr< CDvdRequest >();

  const int version = in.ReadInt32();
#if RSTL_RETAIL_CORRUPTION
  if (version != 2) {
    return;
  }
  const int size = in.ReadInt32();
  for (int i = 0; i < 16; ++i) {
    mDigest.push_back(in.Get< uchar >());
  }
  mHeaderData.resize_uninitialized(size);
  mDvdReq = rstl::auto_ptr< CDvdRequest >(mFile.AsyncRead(mHeaderData.data(), size, 2));
  mAsyncLoadPhase = kAP_SectionTableLoad;
#else
  if (version != 0x30005) {
    char buf[248];
#if NONMATCHING
    snprintf(buf, sizeof(buf),
             "%s: Incompatible pak file version -- Current version is %x, you're using %x",
             mFile.GetFilename().data(), 0x30005, version);
#else
    sprintf(buf, "%s: Incompatible pak file version -- Current version is %x, you're using %x",
            mFile.GetFilename().data(), 0x30005, version);
#endif
    RS_VERIFY_THROW_DIRECT(254, false, false, buf);
    return;
  }

  in.ReadInt32();
  const int nameCount = in.ReadInt32();
  mNameList.reserve(nameCount);

  for (int i = 0; i < nameCount; ++i) {
    const FourCC type = in.Get< FourCC >();
    const CAssetId id = in.Get< CAssetId >();
    const rstl::string name = CStringExtras::ReadString(in);
    IF_PRIME1(mNameList.push_back, mNameList.push_back_unsafe)(
        rstl::pair< rstl::string, SObjectTag >(name, SObjectTag(type, id)));
  }

  mResTableCount = in.ReadInt32();
  mResTableOffset = in.GetReadPosition();
  mAsyncLoadPhase = kAP_DataLoad;

  const int origSize = mHeaderData.size();
  const uint resDataSize = mResTableCount * (sizeof(uint) * 4 + sizeof(CAssetId));
  const int newSize = (resDataSize + mResTableOffset + 31) & ~31;
  if (newSize > origSize) {
    mHeaderData.resize(newSize);
    mDvdReq = rstl::auto_ptr< CDvdRequest >(mFile.AsyncSeekRead(
        mHeaderData.data() + origSize, mHeaderData.size() - origSize, kSO_Begin, origSize));
  } else {
    DataLoad();
  }
#endif
}

#if RSTL_RETAIL_CORRUPTION
void CPakFile::SectionTableLoad() {
  CMemoryInStream in(mHeaderData.data(), mHeaderData.size());
  mDvdReq = rstl::auto_ptr< CDvdRequest >();
  mSections = rstl::vector< TSection >(in);
  mSectionIndex = 0;
  if (!mSections.empty()) {
    const int size = mSections[0].second;
    mHeaderData.resize_uninitialized(size);
    mDvdReq = rstl::auto_ptr< CDvdRequest >(mFile.AsyncRead(mHeaderData.data(), size, 2));
  }
  mAsyncLoadPhase = kAP_DataLoad;
}
#endif

void CPakFile::DataLoad() {
#if RSTL_RETAIL_CORRUPTION
  const TSection& section = mSections[mSectionIndex];
  CMemoryInStream in(mHeaderData.data(), mHeaderData.size());
  mDvdReq = rstl::auto_ptr< CDvdRequest >();
  switch (section.first) {
  case 'STRG': {
    mNameList.clear();
    const int nameCount = in.ReadInt32();
    mNameList.reserve(nameCount);
    for (int i = 0; i < nameCount; ++i) {
      mNameList.push_back_unsafe(in.Get< TNameList::value_type >());
    }
    rstl::sort_by_key(mNameList);
    break;
  }
  case 'RSHD':
    LoadResourceTable(in);
    break;
  }
  ++mSectionIndex;
  if (mSectionIndex < mSections.size() && mSections[mSectionIndex].first == 'DATA') {
    mDataOffset = mFile.GetPosition();
    ++mSectionIndex;
  }
  if (mSectionIndex < mSections.size()) {
    const int size = mSections[mSectionIndex].second;
    mHeaderData.resize_uninitialized(size);
    mDvdReq = rstl::auto_ptr< CDvdRequest >(mFile.AsyncRead(mHeaderData.data(), size, 2));
    return;
  }

  mHeaderData = rstl::vector< uchar, rstl::aligned_allocator >();
  mDvdReq = rstl::auto_ptr< CDvdRequest >();
  for (int i = 0; i < mResInfoBuckets.size(); ++i) {
    CResInfo& info = mResInfoBuckets[i];
    info = CResInfo(info.GetId(), info.GetType(), info.GetOffset() + mDataOffset, info.GetSize(),
                    info.IsCompressed(), info.GetLookaheadAfterResourceSize());
  }
  mAsyncLoadPhase = kAP_WriteHeader;
#else
  mDvdReq = rstl::auto_ptr< CDvdRequest >();
  CMemoryInStream in(&mHeaderData[mResTableOffset], mHeaderData.size() - mResTableOffset);
  RS_DEBUGGER_PRINT("%s: Loading %d resources (%d bytes)\n", mFile.GetFilename().data(),
                    mResTableCount, mResTableCount * sizeof(CResInfo));
  LoadResourceTable(in);
  mAsyncLoadPhase = kAP_Loaded;
#if !defined(TARGET_PC)
  if (mWorldPak) {
    uint size = round_up_32(mResTableCount * sizeof(CResInfo));
    mpARAMHeader = CARAMManager::Alloc(size);
    RS_VERIFY_THROW_DIRECT(322, CARAMManager::IsValidAlloc(mpARAMHeader), false,
                           "Out of ARAM in CPakFile::DataLoad().");
    uint handle = CARAMManager::DMAToARAM(mResInfoBuckets.data(), const_cast< void* >(mpARAMHeader), size,
                                          CARAMManager::kDMAPrio_One);
    CARAMManager::WaitForDMACompletion(handle);
  }
#endif
  mHeaderData = rstl::vector< uchar, rstl::aligned_allocator >();
#if RSTL_PRIME1
  CMemory::OffsetFakeStatics(GetFakeStaticSize());
#else
  UpdateFakeStaticSize();
#endif
#endif
}

#if RSTL_RETAIL_CORRUPTION
void CPakFile::WriteHeader() {
  if (mWorldPak) {
    if (mHeaderFile.null()) {
      mHeaderFile = rs_new CNandFile(GetPakHeaderPath(mFile.GetDecodedFilename().data()),
                                    CNandFile::kM_Replace);
    }
    if (mDvdReq.null()) {
      mDvdReq = rstl::auto_ptr< CDvdRequest >(mHeaderFile->WriteAsync(
          mResInfoBuckets.data(), round_up_32(mResTableCount * sizeof(CResInfo))));
    }
    if (mDvdReq->IsComplete()) {
      mDvdReq = rstl::auto_ptr< CDvdRequest >();
      mHeaderFile = nullptr;
      FinishLoad();
    }
  } else {
    FinishLoad();
  }
}

void CPakFile::FinishLoad() {
  mHeaderData = rstl::vector< uchar, rstl::aligned_allocator >();
  mDvdReq = rstl::auto_ptr< CDvdRequest >();
  mAsyncLoadPhase = kAP_Loaded;
}
#endif

void CPakFile::LoadResourceTable(CMemoryInStream& in) {
#if RSTL_RETAIL_CORRUPTION
  mResTableCount = in.ReadInt32();
#endif
#if RSTL_PRIME1
  int reserveBytes = round_up_32(mResTableCount * static_cast< int >(sizeof(CResInfo))) +
                     static_cast< int >(sizeof(CResInfo)) - 1;
  mResInfoBuckets.reserve(static_cast< uint >(rstl::max_val(reserveBytes, 64)) / sizeof(CResInfo));
#else
  ResListType sortedResources;
  sortedResources.reserve(mResTableCount);
#endif
  if (mBuildDepList) {
    mDepList.reserve(mResTableCount);
  }
  for (int i = 0; i < mResTableCount; ++i) {
    uint flags = in.Get< uint >();
    uint type = in.Get< uint >();
#if RSTL_KYOTO_ASSET_ID_CLASS
    const CAssetId id(in);
#else
    uint id = in.Get< uint >();
#endif
    uint size = in.Get< uint >();
    uint offset = in.Get< uint >();

    IF_PRIME1(mResInfoBuckets.push_back, sortedResources.push_back_unsafe)(
        CResInfo(id, type, offset, size, flags IF_NOT_RSTL_PRIME1(, 0)));
    if (mBuildDepList) {
      IF_PRIME1(mDepList.push_back, mDepList.push_back_unsafe)(id);
    }
  }

#if !RSTL_PRIME1
  for (int i = 0; i < mResTableCount; ++i) {
    CResInfo& info = sortedResources[i];
    if (info.GetSize() <= 8192) {
      uint groupedSize = 0;
      for (int j = i + 1; j < mResTableCount; ++j) {
        const uint nextSize = sortedResources[j].GetSize();
        if (groupedSize + nextSize >= 8192) {
          break;
        }
        groupedSize += nextSize;
      }
      info.SetLookaheadAfterResourceSize(groupedSize);
    }
  }
#endif

  static rstl::less< CResInfo > compare;
#if RSTL_PRIME1
  rstl::sort(mResInfoBuckets.begin(), mResInfoBuckets.end(), compare);
#else
  rstl::sort(sortedResources.begin(), sortedResources.end(), compare);
  RebuildResourceLists(sortedResources);
#endif
}

#if !RSTL_RETAIL_CORRUPTION
int CPakFile::GetFakeStaticSize() const {
  return
#if !RSTL_PRIME1
      mResTableCount * sizeof(CResInfo) +
#endif
      mDepList.size() * sizeof(CAssetId) + mResInfoBuckets.size() * sizeof(CResInfo)
#if !RSTL_PRIME1
      + mBucketOffsets.size() * sizeof(uint)
#endif
      ;
}
#endif

const CPakFile::CResInfo* CPakFile::GetResInfo(CAssetId id) RSTL_PRIME1_CONST {
  if (!IsCompletelyLoaded())
    return nullptr;
  if (mStashedInARAM)
    return nullptr;

#if RSTL_PRIME1
  CResInfo key(id, 'TXTR', 0, 0, 0);
#else
  const uint bucket = GetBucketForId(id);
  ResListType::const_iterator first = mResInfoBuckets.begin() + mBucketOffsets[bucket];
  ResListType::const_iterator last = mResInfoBuckets.begin() + mBucketOffsets[bucket + 1];
#endif

  static rstl::less< CResInfo > compare;
  ResListType::const_iterator it = rstl::lower_bound(
#if RSTL_PRIME1
      mResInfoBuckets.begin(), mResInfoBuckets.end(), key,
#else
      first, last, CResInfo::SearchKey(id),
#endif
      compare);
  if (it == IF_PRIME1(mResInfoBuckets.end(), last) || it->GetId() != id) {
    return nullptr;
  }

  return &*it;
}

const CPakFile::CResInfo*
CPakFile::GetResInfoForLoadDirectionless(CAssetId id) RSTL_PAK_LOAD_CONST {
  if (mStashedInARAM)
    return nullptr;
#if RSTL_PRIME1
  CResInfo key(id, 'TXTR', 0, 0, 0);
#else
  const uint bucket = GetBucketForId(id);
  ResListType::const_iterator first = mResInfoBuckets.begin() + mBucketOffsets[bucket];
  ResListType::const_iterator last = mResInfoBuckets.begin() + mBucketOffsets[bucket + 1];
#endif

  static rstl::less< CResInfo > compare;
  ResListType::const_iterator it = rstl::lower_bound(
#if RSTL_PRIME1
      mResInfoBuckets.begin(), mResInfoBuckets.end(), key,
#else
      first, last, CResInfo::SearchKey(id),
#endif
      compare);
  if (it == IF_PRIME1(mResInfoBuckets.end(), last) || it->GetId() != id) {
    return nullptr;
  }
  const CResInfo* best = &*it;
  int bestDelta = CMath::AbsI(static_cast< int >(it->GetOffset() - mCurrentSeek));
  ++it;
  while (it != IF_PRIME1(mResInfoBuckets.end(), last)) {
    if (it->GetId() != id)
      break;
    const int delta = CMath::AbsI(static_cast< int >(it->GetOffset() - mCurrentSeek));
    if (delta < bestDelta) {
      best = &*it;
      bestDelta = delta;
    }
    ++it;
  }
  mCurrentSeek = best->GetOffset() + best->GetSize();
  return best;
}

const CPakFile::CResInfo*
CPakFile::GetResInfoForLoadPreferForward(CAssetId id) RSTL_PAK_LOAD_CONST {
  if (mStashedInARAM)
    return nullptr;
#if RSTL_PRIME1
  CResInfo key(id, 'TXTR', 0, 0, 0);
#else
  const uint bucket = GetBucketForId(id);
  ResListType::const_iterator first = mResInfoBuckets.begin() + mBucketOffsets[bucket];
  ResListType::const_iterator last = mResInfoBuckets.begin() + mBucketOffsets[bucket + 1];
#endif

  static rstl::less< CResInfo > compare;
  ResListType::const_iterator it = rstl::lower_bound(
#if RSTL_PRIME1
      mResInfoBuckets.begin(), mResInfoBuckets.end(), key,
#else
      first, last, CResInfo::SearchKey(id),
#endif
      compare);
  if (it == IF_PRIME1(mResInfoBuckets.end(), last) || it->GetId() != id) {
    return nullptr;
  }
  const CResInfo* best = &*it;
  int bestDelta = mCurrentSeek - static_cast< int >(IF_PRIME1(best, it)->GetOffset());
  ++it;
  while (it != IF_PRIME1(mResInfoBuckets.end(), last)) {
    if (it->GetId() != id)
      break;
    const int delta = mCurrentSeek - static_cast< int >(it->GetOffset());
    if ((bestDelta < 0 && (delta > 0 || delta > bestDelta)) ||
        (bestDelta >= 0 && delta > 0 && delta < bestDelta)) {
      best = &*it;
      bestDelta = delta;
    }
    ++it;
  }
  mCurrentSeek = best->GetOffset() + best->GetSize();
  return best;
}

const SObjectTag* CPakFile::GetResIdByName(const char* name) const {
  if (!mStashedInARAM) {
#if RSTL_RETAIL_CORRUPTION
    TNameList::const_iterator it = rstl::find_by_key(mNameList, rstl::istring_l(name));
    if (it != mNameList.end()) {
      return &it->second;
    }
#else
    for (AUTO(it, mNameList.begin()); it != mNameList.end(); ++it) {
      const int cmp = CStringExtras::CompareCaseInsensitive(it->first, rstl::string_l(name));
      if (cmp == 0) {
        return &it->second;
      }
    }
#endif
  }
  return nullptr;
}

#if RSTL_RETAIL_CORRUPTION && RSTL_VERSION != RSTL_RM3E
const char* CPakFile::GetResNameById(CAssetId id) const {
  if (!mStashedInARAM) {
    for (TNameList::const_iterator it = mNameList.begin(); it != mNameList.end(); ++it) {
      if (it->second.GetId() == id) {
        return it->first.data();
      }
    }
  }
  return nullptr;
}
#endif

const rstl::vector< CAssetId >* CPakFile::GetDepList() const {
  if (mDepList.size() != 0)
    return &mDepList;
  return nullptr;
}

void CPakFile::StashWorldPak() {
  if (IS_TARGET_PC) {
    return;
  }

  if (mWorldPak) {
    mStashedInARAM = true;
    mDepList = rstl::vector< CAssetId >();
    mResInfoBuckets = ResListType();
#if !RSTL_PRIME1
    mBucketOffsets = rstl::vector< int >();
#if !RSTL_RETAIL_CORRUPTION
    UpdateFakeStaticSize();
#endif
#endif
  }
}

#if !RSTL_PRIME1
void CPakFile::RebuildResourceLists(const ResListType& sortedResources) {
  rstl::reserved_vector< uint, 256 > bucketCounts(256, 0);

#if RSTL_KYOTO_PAK_FILE_CORRUPTION
  const CResInfo defaultResInfo = CResInfo::SearchKey(kInvalidAssetId);
#else
  const CResInfo defaultResInfo = CResInfo(0, 'TXTR', 0, 0, 0, 0);
#endif
  mResInfoBuckets.clear();
  mResInfoBuckets.resize(mResTableCount, defaultResInfo);
  mBucketOffsets.clear();
  mBucketOffsets.reserve(257);
  for (ResListType::const_iterator it = sortedResources.begin(); it != sortedResources.end(); ++it)
    ++bucketCounts[GetBucketForId(it->GetId())];
#if RSTL_KYOTO_PAK_FILE_CORRUPTION
  int firstOffset = 0;
  mBucketOffsets.push_back_unsafe(firstOffset);
  uint offset = 0;
  for (int i = 0; i < 256; ++i) {
    offset += bucketCounts[i];
    bucketCounts[i] = 0;
    mBucketOffsets.push_back_unsafe(offset);
  }
#else
  mBucketOffsets.push_back_unsafe(0);
  uint offset = 0;
  for (int i = 0; i < 256; ++i) {
    offset += bucketCounts[i];
    mBucketOffsets.push_back_unsafe(offset);
    bucketCounts[i] = 0;
  }
#endif

  for (ResListType::const_iterator it = sortedResources.begin(); it != sortedResources.end();
       ++it) {
    uint* counts = bucketCounts.data();
    const int* offsets = mBucketOffsets.data();
    const CResInfo& resource = *it;
    const uint bucket = GetBucketForId(resource.GetId());
    const uint index = offsets[bucket] + counts[bucket];
    mResInfoBuckets[index] = resource;
    ++counts[bucket];
  }

#if RSTL_KYOTO_DEBUG_BUILD
  for (int i = 0; i < mResInfoBuckets.size(); ++i) {
    RS_VERIFY_THROW_DIRECT(699, defaultResInfo.GetId() != mResInfoBuckets[i].GetId(), false,
                           "Bad CResInfo in pak");
  }
#endif
}
#endif

void CPakFile::EnsureWorldPakReady() {
  if (IS_TARGET_PC) {
    return;
  }

  if (mWorldPak && mStashedInARAM) {
#if RSTL_PRIME1
    int reserveBytes = round_up_32(mResTableCount * static_cast< int >(sizeof(CResInfo))) +
                       static_cast< int >(sizeof(CResInfo)) - 1;
    mResInfoBuckets.reserve(static_cast< uint >(rstl::max_val(reserveBytes, 64)) / sizeof(CResInfo));

    for (int i = 0; i < static_cast< int >(mResTableCount); ++i) {
      mResInfoBuckets.push_back(CResInfo(i, 'TXTR', 0, 0, 0));
    }

    uint size = round_up_32(mResTableCount * sizeof(CResInfo));
#else
    ResListType resources;
#if RSTL_KYOTO_PAK_FILE_CORRUPTION
    const CResInfo defaultResInfo(kInvalidAssetId, 'TXTR', 0, 0, 0, 0);
    resources.resize(mResTableCount, defaultResInfo);
#else
    resources.resize_uninitialized(mResTableCount);
#endif
    const uint size = (mResTableCount * sizeof(CResInfo) + 31) & ~31;
#endif

#if RSTL_RETAIL_CORRUPTION
    CNandFile file(GetPakHeaderPath(mFile.GetDecodedFilename().data()), CNandFile::kM_Read);
    file.Read(resources.data(), size);
#elif !defined(TARGET_PC)
    CARAMManager::WaitForDMACompletion(CARAMManager::DMAToMRAM(
        const_cast< void* >(mpARAMHeader), IF_PRIME1(mResInfoBuckets.data(), resources.data()), size,
        CARAMManager::kDMAPrio_One));
#endif
#if !RSTL_PRIME1
    RebuildResourceLists(resources);
#endif

    if (mBuildDepList) {
      mDepList.reserve(mResTableCount);
      for (int i = 0; i < mResTableCount; ++i) {
#if RSTL_PRIME1
        mDepList.push_back(mResInfoBuckets[i].GetId());
#else
        mDepList.push_back_unsafe(resources[i].GetId());
#endif
      }
    }
    mStashedInARAM = false;
#if !RSTL_PRIME1 && !RSTL_RETAIL_CORRUPTION
    UpdateFakeStaticSize();
#endif
  }
}

#if !RSTL_PRIME1 && !RSTL_RETAIL_CORRUPTION
void CPakFile::UpdateFakeStaticSize() {
  const int newSize = GetFakeStaticSize();
  CMemory::OffsetFakeStatics(newSize - mFakeStaticSize);
  mFakeStaticSize = newSize;
}
#endif
