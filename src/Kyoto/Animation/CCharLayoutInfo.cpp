#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"
#include "Kyoto/Animation/CCharLayoutInfo.hpp"

#include "Kyoto/CFactoryFnReturn.hpp"
#include "Kyoto/CFactoryMgr.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#include "rstl/StringExtras.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CFactoryFnReturn FCharLayoutInfo(const SObjectTag& tag, const rstl::auto_ptr< uchar >& buffer,
                                 int size, const CVParamTransfer&) {
  CMemoryInStream in(buffer.get(), size);
  return rs_new_line(25) CCharLayoutInfo(in);
}

CCharLayoutNode::CCharLayoutNode(CInputStream& in)
: mParent(in), mReferenceStanceOffset(in), mRotation(in), mLocalRotation(in), mConnectedParts(in) {}
#else

RSTL_PRIME1_CONST CFactoryFnReturn FCharLayoutInfo(const SObjectTag& tag, CInputStream& in,
                                                   const CVParamTransfer&) {
  return rs_new CCharLayoutInfo(in);
}

CCharLayoutNode::CCharLayoutNode(CInputStream& in)
: mParent(in)
, mReferenceStanceOffset(in)
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
, mRotation(in)
, mLocalRotation(in)
#endif
, mConnectedParts(in) {}
#endif

CCharLayoutInfo::CCharLayoutInfo(CInputStream& in)
: mNodes(rstl::ownership_transfer< TSegIdMap< CCharLayoutNode > >(
      rs_new_line(72) TSegIdMap< CCharLayoutNode >(in)))
, mSegIdList(in)
, mNameMap(in) {
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
  InitializeLinearData();
#endif
}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

void CCharLayoutInfo::InitializeLinearData() {
  const int count = mSegIdList.size();
  mLinearParents.reserve(count);
  mLinearReferenceStanceOffsets.reserve(count);
  mLinearParentOffsets.reserve(count);
  mLinearRotations.reserve(count);
  mLinearRotationMatrices.reserve(count);

  for (int i = 0; i < count; ++i) {
    CSegId id(i);
    const CCharLayoutNode& node = GetSegmentData(id);
    mLinearParents.push_back_unsafe(node.GetParent());
    mLinearReferenceStanceOffsets.push_back_unsafe(node.GetReferenceStanceOffset());
    mLinearParentOffsets.push_back_unsafe(GetFromParentUnrotated(id));
    mLinearRotations.push_back_unsafe(node.GetRotation());
    mLinearRotationMatrices.push_back_unsafe(mLinearRotations[i].BuildTransform());
  }
}
#else

#if !RSTL_PRIME1
// Stripped by the linker; they keep the original template emission order.
static void DeleteSegIdList(CSegIdList* list) { delete list; }

static void CopyNameMap(const rstl::map< rstl::string, CSegId >& names) {
  rstl::map< rstl::string, CSegId > copy(names);
}

void CCharLayoutInfo::InitializeLinearData() {
  const int count = mSegIdList.size();
  mLinearParents.reserve(count);
  mLinearReferenceStanceOffsets.reserve(count);
  mLinearParentOffsets.reserve(count);
  mLinearRotations.reserve(count);
  mLinearLocalRotations.reserve(count);

  for (int i = 0; i < count; ++i) {
    CSegId id(i);
    const CCharLayoutNode& node = GetSegmentData(id);
    mLinearParents.push_back_unsafe(node.GetParent());
    mLinearReferenceStanceOffsets.push_back_unsafe(node.GetReferenceStanceOffset());
    mLinearParentOffsets.push_back_unsafe(GetFromParentUnrotated(id));
    mLinearRotations.push_back_unsafe(node.GetRotation());
    mLinearLocalRotations.push_back_unsafe(node.GetLocalRotation());
  }
}
#endif
#endif

CSegId CCharLayoutInfo::GetSegIdFromString(const rstl::string& bone) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  AUTO(it, mNameMap.find(bone));
  if (it != mNameMap.end()) {
    return it->second;
  }
#else
  rstl::map< rstl::string, CSegId >::const_iterator it = mNameMap.begin();
  const rstl::map< rstl::string, CSegId >::const_iterator end = mNameMap.end();
  for (; it != end; ++it) {
    if (CStringExtras::CompareCaseInsensitive(it->first, bone) == 0) {
      return it->second;
    }
  }
#endif
  return CSegId::Invalid();
}
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && RSTL_VERSION >= RSTL_GM8P_00 && RSTL_VERSION <= RSTL_GM8J_00
// Stripped by the linker; preserves template helper emission order.
static void UnusedLayoutOperation(CSegIdList* list, CCharLayoutNode* node,
                                  const CCharLayoutNode& other) {
  rs_new rstl::vector< CSegId >(other.GetConnectedParts());
  delete node;
  delete list;
  rstl::map< rstl::string, CSegId > names;
  TSegIdMap< CCharLayoutNode > map(uchar(0));
  map.insert(CSegId(0), other);
}
#elif RSTL_PRIME1
// Stripped by the linker; preserves template helper emission order.
static void UnusedLayoutOperation(CSegIdList* list) {
  TSegIdMap< CCharLayoutNode > map(uchar(0));
  delete list;
}
#else
// Stripped by the linker; they keep the original template emission order.
static void InsertLayoutNode(const CCharLayoutNode& node) {
  TSegIdMap< CCharLayoutNode > map(uchar(1));
  map.insert(CSegId(0), node);
}

static void CopyConnectedParts(const CCharLayoutNode& node) {
  rstl::vector< CSegId > parts(node.GetConnectedParts());
}

static void DeleteLayoutNode(CCharLayoutNode* node) { delete node; }
#endif
#endif
