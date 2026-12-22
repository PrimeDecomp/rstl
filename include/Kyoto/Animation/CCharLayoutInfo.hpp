#ifndef _CCHARLAYOUTINFO
#define _CCHARLAYOUTINFO
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/types.h"

#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Animation/CSegIdList.hpp"
#include "Kyoto/Animation/TSegIdMap.hpp"
#include "Kyoto/Math/CQuaternion.hpp"

#include "Kyoto/Math/CVector3f.hpp"

#include "rstl/map.hpp"

#include "rstl/object_owner.hpp"
#include "rstl/auto_ptr.hpp"

#include "rstl/string.hpp"
#include "rstl/vector.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Math/CMatrix3f.hpp"
#endif

class CCharLayoutNode {
public:
  explicit CCharLayoutNode(CInputStream& in);

  ~CCharLayoutNode() {}
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  CSegId GetParent() const { return mParent; }
#else
  const CSegId& GetParent() const { return mParent; }
#endif

  const CVector3f& GetReferenceStanceOffset() const { return mReferenceStanceOffset; }
#if !RSTL_PRIME1
  const CQuaternion& GetRotation() const { return mRotation; }

  const CQuaternion& GetLocalRotation() const { return mLocalRotation; }
#endif

  int GetNumConnectedParts() const { return mConnectedParts.size(); }
  const rstl::vector< CSegId >& GetConnectedParts() const { return mConnectedParts; }

private:
  CSegId mParent;
  CVector3f mReferenceStanceOffset;
#if !RSTL_PRIME1
  CQuaternion mRotation;
  CQuaternion mLocalRotation;
#endif

  rstl::vector< CSegId > mConnectedParts;
};
CHECK_SIZEOF(CCharLayoutNode, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x40 : RSTL_PRIME1 ? 0x20 : 0x40)

class CCharLayoutInfo {
public:
  explicit CCharLayoutInfo(CInputStream& in);

  CSegId GetSegIdFromString(const rstl::string& bone) const;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::map< rstl::string, CSegId >& GetNameMap() const { return mNameMap; }
#endif
  const CCharLayoutNode& GetSegmentData(const CSegId& seg) const { return (*mNodes)[seg]; }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  // Guessed name.
  rstl::vector< CSegId >::const_iterator GetConnectedPartsEnd(const CSegId& seg) const {
    const CCharLayoutNode& node = GetSegmentData(seg);
    return node.GetConnectedParts().begin() + node.GetNumConnectedParts();
  }
#endif
#if !RSTL_PRIME1

  int GetNumSegments() const { return mNodes->GetNumNodes(); }
#endif

  const CSegIdList& GetBodyPartSegIds() const { return mSegIdList; }
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  const CVector3f& GetReferenceStanceOffset(const CSegId& id) const {
    return id != CSegId::Root() ? GetSegmentData(id).GetReferenceStanceOffset() : CVector3f::Zero();
  }
#endif
  CSegId GetOriginalParent(const CSegId& seg) const { return GetSegmentData(seg).GetParent(); }
#if !RSTL_PRIME1

  const rstl::vector< CSegId >& GetLinearParents() const { return mLinearParents; }

  const rstl::vector< CVector3f >& GetLinearReferenceStanceOffsets() const {
    return mLinearReferenceStanceOffsets;
  }
  const rstl::vector< CVector3f >& GetLinearParentOffsets() const { return mLinearParentOffsets; }

  // Guessed name
  const rstl::vector< CQuaternion >& GetLinearRotations() const { return mLinearRotations; }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  // Guessed names
  const rstl::vector< CMatrix3f >& GetLinearRotationMatrices() const {
    return mLinearRotationMatrices;
  }
  const rstl::map< rstl::string, CSegId >& GetNameMap() const { return mNameMap; }
#endif
#endif

  CVector3f GetFromParentUnrotated(const CSegId& id) const {
    const CCharLayoutNode& node = GetSegmentData(id);
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
    const CSegId parent = node.GetParent();
#endif
    return !mNodes->ContainsDataFor(
#if RSTL_PRIME1
               node.GetParent()
#else
               parent
#endif
               )
               ? node.GetReferenceStanceOffset()
               : node.GetReferenceStanceOffset() -
                     GetSegmentData(node.GetParent()).GetReferenceStanceOffset();
  }

private:
  void InitializeLinearData(); // Guessed name.

  rstl::object_owner< TSegIdMap< CCharLayoutNode > > mNodes;
  CSegIdList mSegIdList;
  rstl::map< rstl::string, CSegId > mNameMap;
#if !RSTL_PRIME1
  rstl::vector< CSegId > mLinearParents;
  rstl::vector< CVector3f > mLinearReferenceStanceOffsets;
  rstl::vector< CVector3f > mLinearParentOffsets;
  rstl::vector< CQuaternion > mLinearRotations;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< CMatrix3f > mLinearRotationMatrices; // Guessed name
#else
  rstl::vector< CQuaternion > mLinearLocalRotations;
#endif
#endif
};
CHECK_SIZEOF(CCharLayoutInfo, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x7c : RSTL_PRIME1 ? 0x2c : 0x7c)

#endif // _CCHARLAYOUTINFO
