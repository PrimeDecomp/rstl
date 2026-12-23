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
#include "Kyoto/Math/CMatrix3f.hpp"

class CCharLayoutNode {
public:
  explicit CCharLayoutNode(CInputStream& in);

  ~CCharLayoutNode() {}
  const CSegId& GetParent() const { return mParent; }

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
CHECK_SIZEOF(CCharLayoutNode, RSTL_PRIME1 ? 0x20 : 0x40)

class CCharLayoutInfo {
public:
  explicit CCharLayoutInfo(CInputStream& in);

  CSegId GetSegIdFromString(const rstl::string& bone) const;
  const rstl::map< rstl::string, CSegId >& GetNameMap() const { return mNameMap; }
  const CCharLayoutNode& GetSegmentData(const CSegId& seg) const { return (*mNodes)[seg]; }
  // Guessed name.
  rstl::vector< CSegId >::const_iterator GetConnectedPartsEnd(const CSegId& seg) const {
    const CCharLayoutNode& node = GetSegmentData(seg);
    return node.GetConnectedParts().begin() + node.GetNumConnectedParts();
  }

  int GetNumSegments() const { return mNodes->GetNumNodes(); }

  const CSegIdList& GetBodyPartSegIds() const { return mSegIdList; }
  const CVector3f& GetReferenceStanceOffset(const CSegId& id) const {
    return id != CSegId::Root() ? GetSegmentData(id).GetReferenceStanceOffset() : CVector3f::Zero();
  }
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
#endif
#endif

  CVector3f GetFromParentUnrotated(const CSegId& id) const {
    const CCharLayoutNode& node = GetSegmentData(id);
    const CSegId parent = node.GetParent();
    return !mNodes->ContainsDataFor(parent)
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
CHECK_SIZEOF(CCharLayoutInfo, RSTL_PRIME1 ? 0x2c : 0x7c)

#endif // _CCHARLAYOUTINFO
