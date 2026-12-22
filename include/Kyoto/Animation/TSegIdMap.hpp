#ifndef MP1_TSEGIDMAP_HPP
#define MP1_TSEGIDMAP_HPP
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"
#include "Kyoto/Animation/CCharAnimMemoryMetrics.hpp"
#include "Kyoto/Animation/CSegId.hpp"
#include "rstl/pair.hpp"

#include "rstl/reserved_vector.hpp"

template < typename T >
class TSegIdMap {
public:
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && RSTL_VERSION < RSTL_GM8P_00
  inline
#endif
  TSegIdMap(uchar count);

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  TSegIdMap(CInputStream& in)
  : mBoneCount(0)
  , mCapacity(in.Get< uint >())
  , mIndirectionMap(150, rstl::pair< CSegId, CSegId >(CSegId::Null(), CSegId::Null()))
  , mNodes(reinterpret_cast< T* >(
        rs_new_line_in("TSegIdMapVariableSize.h", 118) char[mCapacity * sizeof(T)]))
  , mCurPrevBone(CSegId::Null()) {
    for (int i = 0; i < mCapacity; ++i) {
      CSegId seg(in);
      T node(in);
      insert(seg, node);
    }
    CCharAnimMemoryMetrics::AddToTotalSize(mCapacity, CCharAnimMemoryMetrics::kASS_Two);
  }
#else
  TSegIdMap(CInputStream& in);
#endif

  ~TSegIdMap();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  T& operator[](const CSegId& id) { return mNodes[mIndirectionMap[id.val()].second.val()]; }
  const T& operator[](const CSegId& id) const {
    return mNodes[mIndirectionMap[id.val()].second.val()];
  }
  int GetNumNodes() const { return mBoneCount; }
  const T& AccessElement(int index) const { return mNodes[index]; }
#else
  T& operator[](const CSegId& id) {
#if RSTL_PRIME1
    int index = mIndirectionMap[id.val()].second;
    return AccessElement(static_cast< uchar >(index));
#else
    return mNodes[mIndirectionMap[id.val()].second.val()];
#endif
  }

  const T& operator[](const CSegId& id) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    uint rawId = id.val();
    return AccessElement(static_cast< uchar >(mIndirectionMap[rawId].second));
#else
    return mNodes[mIndirectionMap[id.val()].second.val()];
#endif
  }
#endif

  bool ContainsDataFor(const CSegId& id) const {
#if RSTL_PRIME1
    return mIndirectionMap[id.val()] != rstl::pair< char, char >(-1, -1);
#else
    return mIndirectionMap[id.val()] !=
           rstl::pair< CSegId, CSegId >(CSegId::Null(), CSegId::Null());
#endif
  }
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
#if !RSTL_PRIME1
  int GetNumNodes() const { return mBoneCount; }
#endif

#if RSTL_PRIME1
  T& AccessElement(int index) {
    T* ptr = mNodes + index;
    return *ptr;
  }
#endif

  const T& AccessElement(int index) const { return mNodes[index]; }
#endif

  void insert(const CSegId& id, const T& value);

private:
  char mBoneCount;
  char mCapacity;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::reserved_vector< rstl::pair< CSegId, CSegId >, 150 > mIndirectionMap;
#else
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  rstl::reserved_vector< rstl::pair< char, char >, 100 > mIndirectionMap;
#else
  rstl::reserved_vector< rstl::pair< CSegId, CSegId >, 100 > mIndirectionMap;
#endif
#endif

  T* mNodes;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  char mCurPrevBone;
#else
  CSegId mCurPrevBone;
#endif
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
typedef TSegIdMap< uchar > TSegIdMapSizeCheck;
CHECK_SIZEOF(TSegIdMapSizeCheck, 0x13c)
template < typename T >
TSegIdMap< T >::TSegIdMap(uchar count)
: mBoneCount(0)
, mCapacity(count)
, mIndirectionMap(150, rstl::pair< CSegId, CSegId >(CSegId::Null(), CSegId::Null()))
, mNodes(nullptr)
, mCurPrevBone(CSegId::Null()) {
  mNodes = reinterpret_cast< T* >(rs_new uchar[count * sizeof(T)]);
  CCharAnimMemoryMetrics::AddToTotalSize(mCapacity, CCharAnimMemoryMetrics::kASS_Two);
}
#else
#if !RSTL_PRIME1
typedef TSegIdMap< uchar > TSegIdMapSizeCheck;
CHECK_SIZEOF(TSegIdMapSizeCheck, 0xd8)
#endif

template < typename T >
TSegIdMap< T >::TSegIdMap(CInputStream& in)
: mBoneCount(0)
, mCapacity(in.Get< uint >())
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
, mIndirectionMap(100, rstl::pair< char, char >(-1, -1))
#else
, mIndirectionMap(100, rstl::pair< CSegId, CSegId >(CSegId::Null(), CSegId::Null()))
#endif
, mNodes(reinterpret_cast< T* >(rs_new char[mCapacity * sizeof(T)]))
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
, mCurPrevBone(0)
#else
, mCurPrevBone(CSegId::Null())
#endif
{
  for (int i = 0; i < mCapacity; ++i) {
    CSegId seg(in);
    T node(in);
    insert(seg, node);
  }
#if !RSTL_PRIME1
  CCharAnimMemoryMetrics::AddToTotalSize(mCapacity, CCharAnimMemoryMetrics::kASS_Two);
#endif
}

template < typename T >
TSegIdMap< T >::TSegIdMap(uchar count)
: mBoneCount(0)
, mCapacity(count)
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
, mIndirectionMap(100, rstl::pair< char, char >(-1, -1))
#else
, mIndirectionMap(100, rstl::pair< CSegId, CSegId >(CSegId::Null(), CSegId::Null()))
#endif
, mNodes(nullptr)
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
, mCurPrevBone(0)
#else
, mCurPrevBone(CSegId::Null())
#endif
{
  mNodes = reinterpret_cast< T* >(rs_new uchar[count * sizeof(T)]);
#if !RSTL_PRIME1
  CCharAnimMemoryMetrics::AddToTotalSize(mCapacity, CCharAnimMemoryMetrics::kASS_Two);
#endif
}
#endif

template < typename T >
TSegIdMap< T >::~TSegIdMap() {
#if RSTL_PRIME1
  const rstl::pair< char, char >* const links = mIndirectionMap.data();
#endif
  CSegId id(mCurPrevBone);
  while (id != CSegId::Null()) {
#if !RSTL_PRIME1
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    const int index = id.val();
#endif
#endif
    (*this)[id].~T();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    id = mIndirectionMap[id.val()].first;
#else
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    id = CSegId(links[static_cast< int >(id.val())].first);
#else
    id = mIndirectionMap.begin()[index].first;
#endif
#endif
  }
#if !RSTL_PRIME1
  CCharAnimMemoryMetrics::SubtractFromTotalSize(mCapacity, CCharAnimMemoryMetrics::kASS_Two);
#endif
  delete[] reinterpret_cast< char* >(mNodes);
}

template < typename T >
void TSegIdMap< T >::insert(const CSegId& id, const T& value) {
  T* node = &mNodes[mBoneCount];
  uchar rawId = id.val();
  new (node) T(value);
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  mIndirectionMap[rawId] = rstl::pair< char, char >(mCurPrevBone, mBoneCount);
  mCurPrevBone = rawId;
#else
  mIndirectionMap[rawId] = rstl::pair< CSegId, CSegId >(mCurPrevBone, CSegId(mBoneCount));
  mCurPrevBone = id;
#endif

  ++mBoneCount;
}

#if RSTL_PRIME1
typedef TSegIdMap< uchar > unk_TSegIdMap;
CHECK_SIZEOF(unk_TSegIdMap, 0xd8)
#endif

#endif // MP1_TSEGIDMAP_HPP
