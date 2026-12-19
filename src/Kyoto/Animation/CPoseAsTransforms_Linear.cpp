#include "Kyoto/Animation/CPoseAsTransforms_Linear.hpp"

#include "Kyoto/Animation/CCharLayoutInfo.hpp"
#include "Kyoto/Animation/CJointData_LinearStorage.hpp"
#include "Kyoto/Math/CQuaternion.hpp"

static rstl::vector< CSegId >::const_iterator ConnectedPartsEnd(const CCharLayoutInfo& layout,
                                                                const CSegId& seg);

CPoseAsTransforms_Linear::CPoseAsTransforms_Linear(int count, int withScale, int withOffsets)
: mElements(count, CElementType(CMatrix3f::Identity(), CVector3f::Zero(), CVector3f::Zero()))
, mScales(withScale == 1 ? count : 0, CVector3f::One())
, mUnscaledRotations(withScale == 1 ? count : 0, CMatrix3f::Identity())
, x30_(withOffsets == 1 ? count : 0, CVector3f::Zero())
, mCacheValid(false)
, mUniformScale(0) {}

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

CTransform4f CPoseAsTransforms_Linear::GetTransform(const CSegId& seg) {
  const CElementType& elem = mElements[seg.val()];
  if (mScales.size() != 0) {
    return CTransform4f(mUnscaledRotations[seg.val()], elem.mOffset);
  }
  return CTransform4f(elem.mRotation, elem.mOffset);
}

void CPoseAsTransforms_Linear::BuildPose(const CCharLayoutInfo& layout,
                                         const CJointData_LinearStorage& data) {
  mCacheValid = false;
  const uchar* translations = data.GetTranslations();
  const CQuaternion* rotations = &data.Rotation(0);
  const CVector3f* scales = &data.Scale(0);
  int stride = data.GetStride();

  const CSegId* parent;
  if (mScales.size() != 0) {
    rstl::vector< CElementType >::iterator elem = mElements.begin();
    parent = layout.GetLinearParents().data();
    rstl::vector< CMatrix3f >::iterator unscaled = mUnscaledRotations.begin();
    rstl::vector< CVector3f >::iterator scale = mScales.begin();

    elem->mRotation = CMatrix3f::Identity();
    elem->mOffset = CVector3f::Zero();
    *unscaled = CMatrix3f::Identity();
    *scale++ = CVector3f::One();

    const uchar* scaleBase = data.GetScales();
    ++parent;
    long i = 1;
    const long count = mElements.size();
    translations += stride;
    rotations = reinterpret_cast< const CQuaternion* >(
        reinterpret_cast< const uchar* >(rotations) + stride);
    ++unscaled;
    ++elem;
    scales = reinterpret_cast< const CVector3f* >(
        reinterpret_cast< const uchar* >(scales) + stride);

    for (; i < count; ++i) {
      const int parentId = parent->val();
      const CElementType& parentElem = mElements[parentId];
      const CMatrix3f& parentRotation = mUnscaledRotations[parentId];
      *scale = *scales;
      *unscaled =
          parentRotation * rotations->BuildTransform();
      elem->mRotation = *unscaled * CMatrix3f::Scale(scale->GetX(), scale->GetY(), scale->GetZ());
      const CVector3f& localOffset = *reinterpret_cast< const CVector3f* >(translations);
      elem->mLocalOffset = localOffset;
      const CVector3f& parentScale =
          *reinterpret_cast< const CVector3f* >(scaleBase + stride * parentId);
      elem->mOffset = parentElem.mOffset +
                      parentRotation *
                          CVector3f::ByElementMultiply(
                              elem->mLocalOffset,
                              parentScale);

      rotations = reinterpret_cast< const CQuaternion* >(
        reinterpret_cast< const uchar* >(rotations) + stride);
      translations += stride;
      scales = reinterpret_cast< const CVector3f* >(
        reinterpret_cast< const uchar* >(scales) + stride);
      ++parent;
      ++unscaled;
      ++scale;
      ++elem;
    }
  } else {
    CElementType* elem = mElements.data();
    parent = layout.GetLinearParents().data();

    elem->mRotation = CMatrix3f::Identity();
    elem->mOffset = CVector3f::Zero();
    translations += stride;
    rotations = reinterpret_cast< const CQuaternion* >(
        reinterpret_cast< const uchar* >(rotations) + stride);
    const long count = mElements.size();
    long i = 1;
    ++elem;
    parent = rstl::advance_iterator(parent, 1);

    for (; i < count; ++i) {
      const CElementType& parentElem = mElements[parent->val()];
      elem->mRotation = parentElem.mRotation *
                        rotations->BuildTransform();
      elem->mLocalOffset = *reinterpret_cast< const CVector3f* >(translations);
      elem->mOffset = parentElem.mOffset + parentElem.mRotation * elem->mLocalOffset;

      rotations = reinterpret_cast< const CQuaternion* >(
        reinterpret_cast< const uchar* >(rotations) + stride);
      translations += stride;
      ++parent;
      ++elem;
    }
  }
}

void CPoseAsTransforms_Linear::SetRotation(const CCharLayoutInfo& layout, const CSegId& seg,
                                           const CMatrix3f& rotation) {
  mCacheValid = false;
  CMatrix3f delta = rotation * GetRotation(seg).GetTranspose();
  RotateHierarchy(layout, seg, delta, 1);
}

void CPoseAsTransforms_Linear::RotateHierarchy(const CCharLayoutInfo& layout, const CSegId& seg,
                                               const CMatrix3f& rotation, int order) {
  int id = seg.val();
  mCacheValid = false;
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
}

static rstl::vector< CSegId >::const_iterator ConnectedPartsEnd(const CCharLayoutInfo& layout,
                                                                const CSegId& seg) {
  const CCharLayoutNode& node = layout.GetSegmentData(seg);
  return node.GetConnectedParts().begin() + node.GetNumConnectedParts();
}

void CPoseAsTransforms_Linear::AllocateScale() {
  mScales.resize(mElements.size(), CVector3f::One());
  mUnscaledRotations.resize(mElements.size(), CMatrix3f::Identity());
}

