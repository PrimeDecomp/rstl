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
  enum { kMaxSegments = RSTL_KYOTO_ANIMATION_ASSET_SETS ? 150 : 100 }; // Guessed name
  // The previous segment and the node index of a segment. Guessed names.
#if RSTL_PRIME1
  typedef char TLink;
#else
  typedef CSegId TLink;
#endif
  typedef rstl::pair< TLink, TLink > TLinkPair;

public:
#if RSTL_PRIME1 && RSTL_VERSION < RSTL_GM8P_00
  inline
#endif
  TSegIdMap(uchar count);

  TSegIdMap(CInputStream& in);

  ~TSegIdMap();
  T& operator[](const CSegId& id) {
    return AccessElement(CSegId(TLink(mIndirectionMap[id.val()].second)).val());
  }

  const T& operator[](const CSegId& id) const {
    uint rawId = id.val();
    return AccessElement(CSegId(mIndirectionMap[rawId].second).val());
  }

  bool ContainsDataFor(const CSegId& id) const {
    return mIndirectionMap[id.val()] != TLinkPair(TLink(RSTL_PRIME1 ? -1 : CSegId::Null().val()),
                                                  TLink(RSTL_PRIME1 ? -1 : CSegId::Null().val()));
  }
  int GetNumNodes() const { return mBoneCount; }

  T& AccessElement(int index) {
    T* ptr = mNodes + index;
    return *ptr;
  }

  const T& AccessElement(int index) const { return mNodes[index]; }

  void insert(const CSegId& id, const T& value);

private:
  char mBoneCount;
  char mCapacity;
  rstl::reserved_vector< TLinkPair, kMaxSegments > mIndirectionMap;

  T* mNodes;
  TLink mCurPrevBone;
};
typedef TSegIdMap< uchar > TSegIdMapSizeCheck;
CHECK_SIZEOF(TSegIdMapSizeCheck, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x13c : 0xd8)

template < typename T >
TSegIdMap< T >::TSegIdMap(CInputStream& in)
: mBoneCount(0)
, mCapacity(in.Get< uint >())
, mIndirectionMap(kMaxSegments, TLinkPair(TLink(RSTL_PRIME1 ? -1 : CSegId::Null().val()),
                                          TLink(RSTL_PRIME1 ? -1 : CSegId::Null().val())))
, mNodes(reinterpret_cast< T* >(
      rs_new_line_in("TSegIdMapVariableSize.h", 118) char[mCapacity * sizeof(T)]))
, mCurPrevBone(CSegId::Null().val()) {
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
, mIndirectionMap(kMaxSegments, TLinkPair(TLink(RSTL_PRIME1 ? -1 : CSegId::Null().val()),
                                          TLink(RSTL_PRIME1 ? -1 : CSegId::Null().val())))
, mNodes(nullptr)
, mCurPrevBone(CSegId::Null().val()) {
  mNodes = reinterpret_cast< T* >(
      rs_new_line_in("TSegIdMapVariableSize.h", 141) uchar[count * sizeof(T)]);
#if !RSTL_PRIME1
  CCharAnimMemoryMetrics::AddToTotalSize(mCapacity, CCharAnimMemoryMetrics::kASS_Two);
#endif
}

template < typename T >
TSegIdMap< T >::~TSegIdMap() {
  CSegId id(mCurPrevBone);
  while (id != CSegId::Null()) {
    (*this)[id].~T();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    id = mIndirectionMap[id.val()].first;
#else
    id = CSegId(mIndirectionMap.begin()[static_cast< int >(id.val())].first);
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
  mIndirectionMap[rawId] = TLinkPair(mCurPrevBone, mBoneCount);
  mCurPrevBone = RSTL_PRIME1 ? rawId : id.val();

  ++mBoneCount;
}

#endif // MP1_TSEGIDMAP_HPP
