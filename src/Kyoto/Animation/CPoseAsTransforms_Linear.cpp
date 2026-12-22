#include "Kyoto/Animation/CPoseAsTransforms_Linear.hpp"

#include "Kyoto/Animation/CCharLayoutInfo.hpp"
#include "Kyoto/Animation/CJointData_LinearStorage.hpp"
#include "Kyoto/Animation/CPoseAsQuaternions.hpp"
#include "Kyoto/Animation/CVisibilityAnimationData.hpp"
#include "Kyoto/Math/CQuaternion.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CPoseAsTransforms_Linear::CPoseAsTransforms_Linear(int count, int withScale, int withOffsets)
: mElements(count, CElementType(CMatrix3f::Identity(), CVector3f::Zero(), CVector3f::Zero(),
                                CVector3f::Zero()))
, mScales(withScale == 1 ? count : 0, CVector3f::One())
, mUnscaledRotations(withScale == 1 ? count : 0, CMatrix3f::Identity())
, x30_(withOffsets == 1 ? count : 0, CVector3f::Zero())
, x40_24_(false)
, mUniformScale(0) {}
#else

static rstl::vector< CSegId >::const_iterator ConnectedPartsEnd(const CCharLayoutInfo& layout,
                                                                const CSegId& seg);

CPoseAsTransforms_Linear::CPoseAsTransforms_Linear(int count, int withScale, int withOffsets)
: mElements(count, CElementType(CMatrix3f::Identity(), CVector3f::Zero(), CVector3f::Zero()))
, mScales(withScale == 1 ? count : 0, CVector3f::One())
, mUnscaledRotations(withScale == 1 ? count : 0, CMatrix3f::Identity())
, x30_(withOffsets == 1 ? count : 0, CVector3f::Zero())
, mCacheValid(false)
, mUniformScale(0) {}

CPoseAsTransforms_Linear::CPoseAsTransforms_Linear(const CPoseAsQuaternions& pose)
: mElements(pose.GetNumSegments(),
            CElementType(CMatrix3f::Identity(), CVector3f::Zero(), CVector3f::Zero()))
, mScales(pose.HasScales() ? pose.GetNumSegments() : 0, CVector3f::One())
, mUnscaledRotations(pose.HasScales() ? pose.GetNumSegments() : 0, CMatrix3f::Identity())
, mCacheValid(false) {
  const int count = mElements.size();
  for (int i = 0; i < count; ++i) {
    const CSegId seg(i);
    if (pose.HasScales()) {
      mElements[i].mRotation = pose.GetTransformMinusOffset(seg);
      mElements[i].mOffset = pose.GetOffset(seg);
      mUnscaledRotations[i] = pose.GetRotation(seg).BuildTransform();
      mScales[i] = pose.GetScale(seg);
    } else {
      mElements[i].mRotation = pose.GetRotation(seg).BuildTransform();
      mElements[i].mOffset = pose.GetOffset(seg);
    }
  }
}
#endif

const CMatrix3f& CPoseAsTransforms_Linear::GetTransformMinusOffset(const CSegId& seg) const {
  return mElements[seg.val()].mRotation;
}

CMatrix3f CPoseAsTransforms_Linear::GetRotation(const CSegId& seg) {
  if (mScales.size() != 0) {
    return mUnscaledRotations[seg.val()];
  }
  return GetTransformMinusOffset(seg);
}

const CVector3f& CPoseAsTransforms_Linear::GetOffset(const CSegId& seg) const {
  return mElements[seg.val()].mOffset;
}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

const CVector3f& CPoseAsTransforms_Linear::GetSkinningOffset(const CSegId& seg) const {
  return mElements[seg.val()].mSkinningOffset;
}

const CVector3f& CPoseAsTransforms_Linear::GetScale(const CSegId& seg) const {
  return mScales[seg.val()];
}
#endif

CTransform4f CPoseAsTransforms_Linear::GetTransform(const CSegId& seg) {
  const CElementType& elem = mElements[seg.val()];
  if (mScales.size() != 0) {
    return CTransform4f(mUnscaledRotations[seg.val()], elem.mOffset);
  }
  return CTransform4f(elem.mRotation, elem.mOffset);
}

void CPoseAsTransforms_Linear::BuildPose(const CCharLayoutInfo& layout,
                                         const CJointData_LinearStorage& data) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  x40_24_ = false;
  const uchar* rotations = data.GetRotations();
  const uchar* translations = data.GetTranslations();
  const uchar* scales = data.GetScales();
  int stride = data.GetStride();
  const CVector3f* referenceOffset = layout.GetLinearReferenceStanceOffsets().data();
  if (mScales.size() != 0 && data.HasScales()) {
    CElementType* elem = mElements.data();
    const CSegId* parent = layout.GetLinearParents().data();
    CMatrix3f* unscaled = mUnscaledRotations.data();
    CVector3f* scale = mScales.data();
    elem->mRotation = CMatrix3f::Identity();
    elem->mOffset = CVector3f::Zero();
    *unscaled = CMatrix3f::Identity();
    *scale++ = CVector3f::One();
    const uchar* scaleBase = data.GetScales();
    rotations += stride;
    translations += stride;
    scales += stride;
    ++elem;
    ++unscaled;
    ++parent;
    ++referenceOffset;
    long count = mElements.size();
    for (int i = 1; i < count; ++i) {
      uchar parentId = parent->val();
      const CElementType& parentElem = mElements[parentId];
      const CMatrix3f& parentRotation = mUnscaledRotations[parentId];
      *scale = *reinterpret_cast< const CVector3f* >(scales);
      *unscaled =
          parentRotation * reinterpret_cast< const CQuaternion* >(rotations)->BuildTransform();
      elem->mRotation = *unscaled * CMatrix3f::Scale(scale->GetX(), scale->GetY(), scale->GetZ());
      elem->mLocalOffset = *reinterpret_cast< const CVector3f* >(translations);
      const CVector3f& parentScale =
          *reinterpret_cast< const CVector3f* >(scaleBase + stride * parentId);
      elem->mOffset = parentElem.mOffset + parentRotation * (elem->mLocalOffset * parentScale);
      elem->mSkinningOffset = elem->mOffset - elem->mRotation * *referenceOffset;
      rotations += stride;
      translations += stride;
      scales += stride;
      ++parent;
      ++referenceOffset;
      ++unscaled;
      ++scale;
      ++elem;
    }
  } else {
    const CSegId* parent = layout.GetLinearParents().data();
    CElementType* elem = mElements.data();
    elem->mRotation = CMatrix3f::Identity();
    elem->mOffset = CVector3f::Zero();
    rotations += stride;
    translations += stride;
    ++parent;
    ++elem;
    ++referenceOffset;
    long count = mElements.size();
    for (int i = 1; i < count; ++i) {
      const CElementType& parentElem = mElements[parent->val()];
      elem->mRotation = parentElem.mRotation *
                        reinterpret_cast< const CQuaternion* >(rotations)->BuildTransform();
      elem->mLocalOffset = *reinterpret_cast< const CVector3f* >(translations);
      elem->mOffset = parentElem.mOffset + parentElem.mRotation * elem->mLocalOffset;
      elem->mSkinningOffset = elem->mOffset - elem->mRotation * *referenceOffset;
      rotations += stride;
      translations += stride;
      ++parent;
      ++elem;
      ++referenceOffset;
    }
  }
#else
  mCacheValid = false;
  CJointPoseCursor joint(data);

  if (mScales.size() != 0) {
    rstl::vector< CSegId >::const_iterator parent = layout.GetLinearParents().begin();
    rstl::vector< CElementType >::iterator elem = mElements.begin();
    rstl::vector< CMatrix3f >::iterator unscaled = mUnscaledRotations.begin();
    rstl::vector< CVector3f >::iterator scale = mScales.begin();

    elem->mRotation = CMatrix3f::Identity();
    elem->mOffset = CVector3f::Zero();
    *unscaled = CMatrix3f::Identity();
    *scale++ = CVector3f::One();

    ++parent;
    ++elem;
    ++unscaled;
    joint.NextRotation();
    joint.NextTranslation();
    joint.NextScale();

    const long count = mElements.size();
    for (int i = 1; i < count; ++i) {
      const int parentId = parent->val();
      const CElementType& parentElem = mElements[parentId];
      const CMatrix3f& parentRotation = mUnscaledRotations[parentId];
      *scale = joint.GetScale();
      *unscaled = parentRotation * joint.GetRotation().BuildTransform();
      elem->mRotation = *unscaled * CMatrix3f::Scale(scale->GetX(), scale->GetY(), scale->GetZ());
      elem->mLocalOffset = joint.GetTranslation();
      elem->mOffset = parentElem.mOffset +
                      parentRotation * CVector3f::ByElementMultiply(elem->mLocalOffset,
                                                                    joint.GetJointScale(parentId));

      joint.NextRotation();
      joint.NextTranslation();
      joint.NextScale();
      ++parent;
      ++unscaled;
      ++scale;
      ++elem;
    }
  } else {
    const CSegId* parent = layout.GetLinearParents().data();
    CElementType* const elements = mElements.data();
    CElementType* elem = elements;

    elem->mRotation = CMatrix3f::Identity();
    elem->mOffset = CVector3f::Zero();

    joint.NextRotation();
    joint.NextTranslation();
    ++parent;
    ++elem;

    const long count = mElements.size();
    for (int i = 1; i < count; ++i) {
      const CElementType& parentElem = mElements[parent->val()];
      elem->mRotation = parentElem.mRotation * joint.GetRotation().BuildTransform();
      elem->mLocalOffset = joint.GetTranslation();
      elem->mOffset = parentElem.mOffset + parentElem.mRotation * elem->mLocalOffset;

      joint.NextRotation();
      joint.NextTranslation();
      ++parent;
      ++elem;
    }
  }
#endif
}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

void CPoseAsTransforms_Linear::SetRotationAndUpdateChildOffsets(const CCharLayoutInfo& layout,
                                                                const CSegId& seg,
                                                                const CMatrix3f& rotation) {
  int id = seg.val();
  x40_24_ = false;
  CElementType& elem = mElements[id];
  if (mScales.size() == 0) {
    elem.mRotation = rotation;
  } else {
    const CVector3f& scale = mScales[id];
    elem.mRotation = rotation * CMatrix3f::Scale(scale.GetX(), scale.GetY(), scale.GetZ());
    mUnscaledRotations[id] = rotation;
  }

  if (layout.GetSegmentData(CSegId(seg)).GetNumConnectedParts() >= 2) {
    rstl::vector< CSegId >::const_iterator it =
        layout.GetSegmentData(seg).GetConnectedParts().begin();
    rstl::vector< CSegId >::const_iterator end = layout.GetConnectedPartsEnd(seg);
    ++it;
    bool hasScale = mScales.size() != 0;
    const CVector3f& scale = hasScale ? mScales[id] : CVector3f::One();
    const CMatrix3f& parentRotation = hasScale ? mUnscaledRotations[id] : elem.mRotation;
    for (; it != end; ++it) {
      CElementType& child = mElements[it->val()];
      child.mOffset = elem.mOffset + parentRotation * (child.mLocalOffset * scale);
    }
  }
}

void CPoseAsTransforms_Linear::UpdateVisibility(const CVisibilityAnimationDataReader& data) {
  uint count = data.GetBitFlagsArraySize();
  mVisibility.resize_uninitialized(count);
  for (uchar i = 0; i < count; ++i) {
    const uint index = i;
    mVisibility[index] = data.GetVisibilityBitFlags(i);
  }
}

void CPoseAsTransforms_Linear::ClearVisibility() { mVisibility.clear(); }
#endif

void CPoseAsTransforms_Linear::SetRotation(const CCharLayoutInfo& layout, const CSegId& seg,
                                           const CMatrix3f& rotation) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  x40_24_ = false;
#else
  mCacheValid = false;
#endif
  CMatrix3f delta = rotation * GetRotation(seg).GetTranspose();
  RotateHierarchy(layout, seg, delta, 1);
}

void CPoseAsTransforms_Linear::RotateHierarchy(const CCharLayoutInfo& layout, const CSegId& seg,
                                               const CMatrix3f& rotation, int order) {
  int id = seg.val();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  x40_24_ = false;
#else
  mCacheValid = false;
#endif
  CElementType& elem = mElements[id];
  if (mScales.size() == 0) {
    if (order == 1) {
      elem.mRotation = rotation * elem.mRotation;
    } else {
      elem.mRotation = elem.mRotation * rotation;
    }
    elem.mRotation = elem.mRotation.Orthonormalized();
  } else {
    CMatrix3f unscaled(CMatrix3f::Identity());
    if (order == 1) {
      unscaled = rotation * elem.mRotation;
    } else {
      unscaled = elem.mRotation * rotation;
    }
    const CVector3f& scale = mScales[id];
    elem.mRotation = unscaled * CMatrix3f::Scale(scale.GetX(), scale.GetY(), scale.GetZ());
    mUnscaledRotations[id] = unscaled;
  }

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  if (layout.GetSegmentData(seg).GetNumConnectedParts() >= 2) {
    rstl::vector< CSegId >::const_iterator it =
        layout.GetSegmentData(seg).GetConnectedParts().begin();
    rstl::vector< CSegId >::const_iterator end = layout.GetConnectedPartsEnd(seg);
    ++it;
    bool hasScale = mScales.size() != 0;
    const CVector3f& scale = hasScale ? mScales[id] : CVector3f::One();
    const CMatrix3f& parentRotation = hasScale ? mUnscaledRotations[id] : elem.mRotation;
    for (; it != end; ++it) {
      CElementType& child = mElements[it->val()];
      child.mOffset = elem.mOffset + parentRotation * (child.mLocalOffset * scale);
      RotateHierarchy(layout, *it, rotation, order);
    }
  }
#else
  if (layout.GetSegmentData(CSegId(seg)).GetNumConnectedParts() >= 2) {
    rstl::vector< CSegId >::const_iterator it =
        layout.GetSegmentData(seg).GetConnectedParts().begin();
    rstl::vector< CSegId >::const_iterator end = ConnectedPartsEnd(layout, seg);
    ++it;
    bool hasScale = mScales.size() != 0;
    const CVector3f& scale = hasScale ? mScales[id] : CVector3f::One();
    const CMatrix3f& parentRotation = hasScale ? mUnscaledRotations[id] : elem.mRotation;
    for (; it != end; ++it) {
      CElementType& child = mElements[it->val()];
      child.mOffset =
          elem.mOffset + parentRotation * CVector3f::ByElementMultiply(child.mLocalOffset, scale);
      RotateHierarchy(layout, *it, rotation, order);
    }
  }
#endif
}
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS

static rstl::vector< CSegId >::const_iterator ConnectedPartsEnd(const CCharLayoutInfo& layout,
                                                                const CSegId& seg) {
  const CCharLayoutNode& node = layout.GetSegmentData(seg);
  return node.GetConnectedParts().begin() + node.GetNumConnectedParts();
}
#endif

void CPoseAsTransforms_Linear::AllocateScale() {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  mScales.resize(mElements.size(), CVector3f::Zero());
#else
  mScales.resize(mElements.size(), CVector3f::One());
#endif
  mUnscaledRotations.resize(mElements.size(), CMatrix3f::Identity());
}

