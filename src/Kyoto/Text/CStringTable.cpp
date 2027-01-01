#define RS_TTOKEN_FILE "TToken.H"

#include "Kyoto/Text/CStringTable.hpp"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/Basics/COsContext.hpp"
#include "Kyoto/CDvdRequest.hpp"
#include "Kyoto/CFactoryMgr.hpp"
#include "Kyoto/CResFactory.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#include "rstl/RstlVersions.h"
#if RSTL_RETAIL_CORRUPTION
#include "rstl/StringExtras.hpp"
#endif
#include "rstl/algorithm.hpp"
#include "rstl/pair.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/vector.hpp"
#include "string.h"

namespace {
const uint kCookie = 0x87654321;
const uint kMinSupportedVersion = 0;
const uint kVersion = RSTL_RETAIL_CORRUPTION ? 3 : (RSTL_CSTRINGTABLE_NAME_TABLES ? 1 : 0);
} // namespace

#if RSTL_RETAIL_CORRUPTION
const SMemoryFactoryRegistration skStringTableFactory('STRG', FStringTableFactory,
                                                      IAllocator::kHI_MEM2);
static const rstl::wstring skInvalidString = rstl::wstring_l(L"Invalid");
#else
static const wchar_t skInvalidString[] = L"Invalid";
#endif
#if RSTL_CSTRINGTABLE_RELOAD_SUPPORT || NONMATCHING
const FourCC skLanguages[] = {'ENGL', 'GERM', 'FREN', 'SPAN', 'ITAL', 'DUTC', 'JAPN'};
static FourCC mCurrentLanguage = skLanguages[0];
#else
static FourCC mCurrentLanguage = 'ENGL';
#endif

struct SLanguageInfo {
  FourCC mLanguage;
  uint mOffset;
#if !RSTL_PRIME1
  uint mSize;
#endif
};

struct SStringNameLess {
  template < typename T >
  bool operator()(const T& a, const T& b) const {
    return strcmp(a.mName, b.mName) < 0;
  }
};

// Guessed name
template < typename It, typename T >
static inline It LowerBoundName(It begin, It end, const T& key) {
  SStringNameLess cmp;
  return rstl::lower_bound(begin, end, key, cmp);
}

void CStringTable::SetLanguage(int language) { mCurrentLanguage = skLanguages[language]; }

CStringTable::CStringTable(CInputStream& in)
#if RSTL_RETAIL_CORRUPTION
: mVersion(0), mStringCount(0)
#else
: mStringCount(0)
#endif
#if RSTL_PRIME1
, mData(NULL)
#else
, mNameCount(0)
, mData(nullptr)
, mNames(nullptr)
, mStrings(nullptr)
#endif
#if RSTL_CSTRINGTABLE_RELOAD_SUPPORT
, mReloadData(nullptr) {
  Load(in);
}

CStringTable::~CStringTable() {
#if RSTL_RETAIL_CORRUPTION
  if (!mData.null()) {
    mData = nullptr;
  }
  if (!mNameData.null()) {
    mNameData = nullptr;
  }
  if (!mStringData.null()) {
    mStringData = nullptr;
  }
#endif
}

void CStringTable::Load(CInputStream& in)
#endif
{
  const uint header = in.ReadInt32();
  RS_VERIFY_THROW_DIRECT(84, header == kCookie, false, "Bad header for string table");
#if RSTL_RETAIL_CORRUPTION
  mVersion = in.ReadInt32();
  const uint version = mVersion;
#else
  const uint version = in.Get< uint >();
#endif
  RS_VERIFY_THROW_DIRECT(
      88, version >= kMinSupportedVersion && version <= kVersion, false,
      CBasics::Stringize("Bad version for string table: expected %d, got %d", kVersion, version));
  int numLanguages = in.Get< int >();
  RS_VERIFY_THROW_DIRECT(91, numLanguages > 0, false,
                         "Fatal error: No languages specified for this string table.");
  mStringCount = in.Get< int >();
  RS_VERIFY_THROW_DIRECT(94, numLanguages < COsContext::kLang_Count, false,
                         "Too many languages in string table!\n");

#if RSTL_RETAIL_CORRUPTION
  if (mVersion < 3) {
    LoadLegacy(in, numLanguages);
  } else {
    LoadPooled(in, numLanguages);
  }
}

void CStringTable::LoadLegacy(CInputStream& in, int numLanguages) {
  const int& version = mVersion;
#endif
  // Language Definitions
#if RSTL_PRIME1
  rstl::vector< rstl::pair< FourCC, uint > > langOffsets(numLanguages);
  for (int i = 0; i < numLanguages; ++i) {
    langOffsets.push_back(in.Get< rstl::pair< FourCC, uint > >());
  }
#define languages reinterpret_cast< SLanguageInfo* >(langOffsets.data())
#else
  rstl::reserved_vector< SLanguageInfo, COsContext::kLang_Count > languages;
  for (int i = 0; i < numLanguages; ++i) {
    FourCC language = in.Get< FourCC >();
    uint offset = in.ReadUint32();
    uint size = version > 0 ? in.Get< uint >() : 0;
    SLanguageInfo info = {language, offset, size};
    languages.push_back(info);
  }
#endif

  // Language Offsets
  uint offset = languages[0].mOffset;
  IF_NOT_RSTL_PRIME1(uint size = languages[0].mSize);
  for (int i = 0; i < numLanguages; ++i) {
    if (languages[i].mLanguage == mCurrentLanguage) {
      offset = languages[i].mOffset;
      IF_NOT_RSTL_PRIME1(size = languages[i].mSize);
      break;
    }
  }

  // Name table
#if RSTL_CSTRINGTABLE_NAME_TABLES
  if (version > 0) {
    mNameCount = in.Get(TType< int >());
    uint namesSize = in.Get(TType< uint >());
#if RSTL_RETAIL_CORRUPTION
    mData = static_cast< uchar* >(rs_aligned_new_mem2_line(namesSize + size, 136));
#else
    mData = rs_new_line(136) uchar[namesSize + size];
#endif

#if STRINGTABLE_NONMATCHING
#if RSTL_RETAIL_CORRUPTION
    mNativeNames.clear();
#endif
    in.ReadBytes(mData.get(), namesSize);
    CMemoryInStream names(mData.get(), namesSize);
    for (int i = 0; i < mNameCount; ++i) {
      const uint nameOffset = names.ReadInt32();
      const int index = names.ReadInt32();
      SStringName entry = {reinterpret_cast< const char* >(mData.get()) + nameOffset, index};
      mNativeNames.push_back(entry);
    }
    mNames = mNativeNames.data();
#else
    mNames = reinterpret_cast< SStringName* >(mData.get());
    mStrings = reinterpret_cast< const StringUnit** >(mData.get() + namesSize);
    in.ReadBytes(mNames, namesSize);
#endif
  }
#endif

#if RSTL_RETAIL_CORRUPTION
  typedef int SkipIndex;
#else
  typedef uint SkipIndex;
#endif
  for (SkipIndex i = 0; i < offset; ++i) {
    in.ReadChar();
  }

#if STRINGTABLE_NONMATCHING
  IF_RSTL_PRIME1(uint size = 0);
  LoadStringsNative(in, size, version);
#elif RSTL_PRIME1
  uint dataLen = in.Get< uint >();
  mData = rs_new uchar[dataLen];
  in.ReadBytes(mData.get(), dataLen);
#else
  if (version == 0) {
    size = in.Get(TType< uint >());
#if RSTL_RETAIL_CORRUPTION
    mData = static_cast< uchar* >(rs_aligned_new_mem2_line(size, 157));
#else
    mData = rs_new_line(157) uchar[size];
#endif
    mStrings = reinterpret_cast< const StringUnit** >(mData.get());
  }
  in.ReadBytes(mStrings, size);
#if RSTL_RETAIL_CORRUPTION
  OnStringDataSize(size);
#endif

  if (version > 0) {
#if RSTL_RETAIL_CORRUPTION
    FixupNames();
#else
    SStringName* entry = mNames;
    for (int i = 0; i < mNameCount; ++i, ++entry) {
      entry->mName += reinterpret_cast< uint >(mNames);
    }
#endif
  }

  uint* entry = reinterpret_cast< uint* >(mStrings);
  for (int i = 0; i < mStringCount; ++i, ++entry) {
    *entry += reinterpret_cast< uint >(mStrings);
  }
#endif
}

#if RSTL_RETAIL_CORRUPTION
void CStringTable::LoadPooled(CInputStream& in, int numLanguages) {
  mNameCount = in.ReadInt32();
  uint namesSize = in.ReadUint32();
  mNameData = static_cast< uchar* >(rs_aligned_new_mem2_line(namesSize, -1));
  mNames = reinterpret_cast< SStringName* >(mNameData.get());
  in.ReadBytes(mNames, namesSize);

  int language = 0;
  for (int i = 0; i < numLanguages; ++i) {
    FourCC lang = in.Get< FourCC >();
    if (lang == mCurrentLanguage) {
      language = i;
    }
  }

  uint dataOffset = mStringCount * sizeof(uint);
  uint recordSize = sizeof(uint) + dataOffset;
  in.ReadBytes(nullptr, language * recordSize);
  uint size = in.ReadUint32();
  mStringData = static_cast< uchar* >(rs_aligned_new_mem2_line(dataOffset + size, -1));
  mStrings = reinterpret_cast< const void** >(mStringData.get());
  in.ReadBytes(mStrings, dataOffset);
  uint remaining = numLanguages - language - 1;
  in.ReadBytes(nullptr, remaining * recordSize);

  OnStringDataSize(size);

  uint position = 0;
#if STRINGTABLE_NONMATCHING
  mNativeUtf8Strings.clear();
  CMemoryInStream offsets(mStringData.get(), dataOffset);
#else
  uint* offsets = reinterpret_cast< uint* >(mStrings);
#endif
  for (int i = 0; i < mStringCount; ++i) {
#if STRINGTABLE_NONMATCHING
    uint offset = offsets.ReadUint32();
#else
    uint offset = offsets[i];
#endif
    uint skip = offset - position;
    in.ReadBytes(nullptr, skip);
    position += skip;
    uint length = in.ReadUint32();
    position += sizeof(uint);
    uchar* data = reinterpret_cast< uchar* >(mStrings) + dataOffset;
    in.ReadBytes(data, length);
    position += length;
#if STRINGTABLE_NONMATCHING
    mNativeUtf8Strings.push_back(rstl::string(reinterpret_cast< const char* >(data)));
#else
    offsets[i] = reinterpret_cast< uint >(mStrings) + dataOffset;
#endif
    dataOffset += length;
  }
  FixupNames();
}

void CStringTable::OnStringDataSize(uint) {}

void CStringTable::FixupNames() {
#if STRINGTABLE_NONMATCHING
  mNativeNames.clear();
  CMemoryInStream names(mNameData.get(), mNameCount * 8);
  for (int i = 0; i < mNameCount; ++i) {
    const char* name = reinterpret_cast< const char* >(mNameData.get()) + names.ReadUint32();
    SStringName entry = {name, names.ReadInt32()};
    mNativeNames.push_back(entry);
  }
  mNames = mNativeNames.data();
#else
  SStringName* entry = mNames;
  for (int i = 0; i < mNameCount; ++i, ++entry) {
    entry->mName += reinterpret_cast< uint >(mNames);
  }
#endif
}
#endif

#if STRINGTABLE_NONMATCHING
void CStringTable::LoadStringsNative(CInputStream& in, uint size, uint version) {
  mNativeStrings.clear();
#if RSTL_RETAIL_CORRUPTION
  mNativeUtf8Strings.clear();
#endif

  if (version == 0) {
    size = in.Get< uint >();
  }
  
  rstl::vector< uchar > data(size, uchar(0));
  in.ReadBytes(data.data(), size);
  if (mStringCount < 0 || static_cast< uint >(mStringCount) > size / sizeof(uint)) {
    mStringCount = 0;
    return;
  }

  CMemoryInStream offsets(data.data(), mStringCount * sizeof(uint));
  mNativeStrings.reserve(mStringCount);
  for (int i = 0; i < mStringCount; ++i) {
    uint pos = offsets.ReadLong();
#if RSTL_RETAIL_CORRUPTION
    if (version == 2) {
      uint end = pos;
      while (end < size && data[end] != 0) {
        ++end;
      }
      mNativeUtf8Strings.push_back(end < size
          ? rstl::string(reinterpret_cast< const char* >(data.data() + pos), end - pos)
          : rstl::string_l("Invalid"));
      continue;
    }
#endif
    rstl::vector< wchar_t > text;
    bool terminated = false;
    while (pos <= size && size - pos >= sizeof(ushort)) {
      ushort unit;
      memcpy(&unit, data.data() + pos, sizeof(unit));
      uint codepoint = CBasics::SwapBytes(unit);
      pos += sizeof(unit);
      if (codepoint == 0) {
        terminated = true;
        break;
      }

      // Preserve UTF-16 on 16-bit wchar_t hosts; combine surrogate pairs on
      // hosts whose wide characters can hold a complete Unicode code point.
      if (sizeof(wchar_t) > sizeof(ushort) && codepoint >= 0xd800 && codepoint <= 0xdbff &&
          size - pos >= sizeof(ushort)) {
        memcpy(&unit, data.data() + pos, sizeof(unit));
        const ushort low = CBasics::SwapBytes(unit);
        if (low >= 0xdc00 && low <= 0xdfff) {
          codepoint = 0x10000 + ((codepoint - 0xd800) << 10) + low - 0xdc00;
          pos += sizeof(unit);
        }
      }
      text.push_back(static_cast< wchar_t >(codepoint));
    }
    if (!terminated) {
      text.clear();
      for (const wchar_t* c = L"Invalid"; *c; ++c) {
        text.push_back(*c);
      }
    }
    text.push_back(0);
    mNativeStrings.push_back(text);
  }
}
#endif

CStringTable::StringResult CStringTable::GetString(int idx) const {
  if (idx < 0 || idx >= mStringCount) {
    return skInvalidString;
  }
#if RSTL_RETAIL_CORRUPTION && !STRINGTABLE_NONMATCHING
  const void** strings = mStrings;
  if (mVersion > 1) {
    return CStringExtras::ConvertUTF8ToUNICODE(
        rstl::string_l(static_cast< const char* >(strings[idx])));
  }
  return static_cast< const wchar_t* >(strings[idx]);
#elif STRINGTABLE_NONMATCHING
#if RSTL_RETAIL_CORRUPTION
  if (mVersion > 1) {
    return CStringExtras::ConvertUTF8ToUNICODE(mNativeUtf8Strings[idx]);
  }
#endif
  return mNativeStrings[idx].data();
#elif RSTL_PRIME1
  int offset = *(reinterpret_cast< const int* >(mData.get()) + idx);
  return reinterpret_cast< const wchar_t* >(mData.get() + offset);
#else
  return mStrings[idx];
#endif
}

#if RSTL_CSTRINGTABLE_NAME_TABLES
int CStringTable::GetStringIndexByName(const char* name) const {
  SStringName* begin = mNames;
  if (mNameCount > 0 && *name != '\0') {
    SStringName* end = begin + mNameCount;
    SStringName key = {name};
    SStringName* it = LowerBoundName(begin, end, key);
    if (it != end && strcmp(it->mName, name) == 0) {
      return it->mIndex;
    }
  }
  return -1;
}

#if RSTL_RETAIL_CORRUPTION
const char* CStringTable::GetStringNameByIndex(uint index) const {
  const SStringName* name = mNames;
  for (int i = 0; i < mNameCount; ++name, ++i) {
    if (index == name->mIndex) {
      return mNames[i].mName;
    }
  }
  return nullptr;
}
#endif

CStringTable::StringResult CStringTable::GetStringByName(const char* name) const {
  return GetString(GetStringIndexByName(name));
}
#endif

#if RSTL_CSTRINGTABLE_RELOAD_SUPPORT
void CStringTable::Reload(CAssetId id, CResFactory& factory) {
  mReloadData = nullptr;
  mReloadData = rs_new_line(267) SReloadData(id, factory);
}

void CStringTable::TryFinishReload() const {
  SReloadData* data = mReloadData.get();
  if (data != nullptr && data->mRequest->IsComplete()) {
    CMemoryInStream in(data->mBuffer.get(), data->mSize);
    const_cast< CStringTable* >(this)->Load(in);
    mReloadData = nullptr;
  }
}

bool CStringTable::IsReloading() const { return !mReloadData.null(); }

CStringTable::SReloadData::SReloadData(CAssetId id, CResFactory& factory) : mRequest(nullptr) {
  const SObjectTag tag('STRG', id);
  mSize = factory.ResourceSize(tag);
  mBuffer = static_cast< uchar* >(rs_aligned_new_line(mSize, 298));
  mRequest =
      factory.GetResLoader().LoadResourceAsync(tag, reinterpret_cast< char* >(mBuffer.get()));
}

CStringTable::SReloadData::~SReloadData() {}
#endif // RSTL_CSTRINGTABLE_RELOAD_SUPPORT

#if RSTL_RETAIL_CORRUPTION
CFactoryFnReturn FStringTableFactory(const SObjectTag& tag, const rstl::auto_ptr< uchar >* buffers,
                                     const int* sizes, int count, const CVParamTransfer& xfer) {
  CMemoryInStream in(buffers[0].get(), sizes[0]);
  return rs_new_line(313) CStringTable(in);
}
#elif RSTL_KYOTO_BUFFER_FACTORIES
CFactoryFnReturn FStringTableFactory(const SObjectTag& tag, const rstl::auto_ptr< uchar >& buffer,
                                     int size, const CVParamTransfer& xfer) {
  CMemoryInStream in(buffer.get(), size);
  return rs_new_line(313) CStringTable(in);
}
#else
RSTL_PRIME1_CONST CFactoryFnReturn FStringTableFactory(const SObjectTag& tag, CInputStream& in,
                                                       const CVParamTransfer& xfer) {
  return rs_new CStringTable(in);
}
#endif
