#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"
#include "Kyoto/Animation/CCharLayoutInfo.hpp"

#include "Kyoto/CFactoryFnReturn.hpp"
#include "Kyoto/CFactoryMgr.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#include "rstl/StringExtras.hpp"
RSTL_PRIME1_CONST CFactoryFnReturn FCharLayoutInfo(const SObjectTag& tag,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                                                   const rstl::auto_ptr< uchar >& buffer, int size,
#else
                                                   CInputStream& in,
#endif
                                                   const CVParamTransfer&) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CMemoryInStream in(buffer.get(), size);
#endif
  return rs_new_line(25) CCharLayoutInfo(in);
}

CCharLayoutNode::CCharLayoutNode(CInputStream& in)
: mParent(in)
, mReferenceStanceOffset(in)
#if !RSTL_PRIME1
, mRotation(in)
, mLocalRotation(in)
#endif
, mConnectedParts(in) {}

CCharLayoutInfo::CCharLayoutInfo(CInputStream& in)
: mNodes(rstl::ownership_transfer< TSegIdMap< CCharLayoutNode > >(
      rs_new_line(72) TSegIdMap< CCharLayoutNode >(in)))
, mSegIdList(in)
, mNameMap(in) {
#if !RSTL_PRIME1
  InitializeLinearData();
#endif
}

#if !RSTL_PRIME1
// Stripped by the linker; they keep the original template emission order.
static void DeleteSegIdList(CSegIdList* list) { delete list; }

static void CopyNameMap(const rstl::map< rstl::string, CSegId >& names) {
  rstl::map< rstl::string, CSegId > copy(names);
}

#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
// Guessed name; stripped from the link.
static CSegIdList* CloneSegIdList(const CCharLayoutInfo& info) {
  return rs_new_line(83) CSegIdList(info.GetBodyPartSegIds());
}

// Guessed name; stripped from the link.
static rstl::vector< CMatrix3f >* CloneRotationMatrices(const CCharLayoutInfo& info) {
  const rstl::vector< CMatrix3f > matrices(info.GetLinearRotationMatrices());
  return rs_new_line(102) rstl::vector< CMatrix3f >(matrices);
}
#endif

void CCharLayoutInfo::InitializeLinearData() {
  int count = mSegIdList.size();
  mLinearParents.reserve(count);
  mLinearReferenceStanceOffsets.reserve(count);
  mLinearParentOffsets.reserve(count);
  mLinearRotations.reserve(count);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  mLinearRotationMatrices.reserve(count);
#else
  mLinearLocalRotations.reserve(count);
#endif

  for (int i = 0; i < count; ++i) {
    CSegId id(i);
#if RSTL_KYOTO_LAYOUT_NODE_MAP_LOOKUP
    const CCharLayoutNode& node = (*mNodes)[id];
#else
    const CCharLayoutNode& node = GetSegmentData(id);
#endif
    mLinearParents.push_back_unsafe(node.GetParent());
    mLinearReferenceStanceOffsets.push_back_unsafe(node.GetReferenceStanceOffset());
    mLinearParentOffsets.push_back_unsafe(GetFromParentUnrotated(id));
    mLinearRotations.push_back_unsafe(node.GetRotation());
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    mLinearRotationMatrices.push_back_unsafe(mLinearRotations[i].BuildTransform());
#else
    mLinearLocalRotations.push_back_unsafe(node.GetLocalRotation());
#endif
  }
}
#endif

CSegId CCharLayoutInfo::GetSegIdFromString(const rstl::string& bone) const {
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

#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
// Guessed name; stripped from the link.
static CCharLayoutInfo* CreateLayoutInfo(CInputStream& in) {
  return rs_new_line(204) CCharLayoutInfo(in);
}
#endif
