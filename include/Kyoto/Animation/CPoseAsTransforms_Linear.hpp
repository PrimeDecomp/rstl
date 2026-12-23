#ifndef _CPOSEASTRANSFORMS_LINEAR
#define _CPOSEASTRANSFORMS_LINEAR

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Math/CMatrix3f.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include "Kyoto/Math/CVector3f.hpp"

#include "rstl/vector.hpp"

class CCharLayoutInfo;
class CJointData_LinearStorage;
class CPoseAsQuaternions;
class CVisibilityAnimationDataReader;

class CPoseAsTransforms_Linear {
public:
  class CElementType {
  public:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    CElementType(const CMatrix3f& rotation, const CVector3f& offset, const CVector3f& localOffset,
                 const CVector3f& skinningOffset = CVector3f::Zero())
    : mRotation(rotation)
    , mOffset(offset)
    , mLocalOffset(localOffset)
    , mSkinningOffset(skinningOffset) {}
#else
    CElementType(const CMatrix3f& rotation, const CVector3f& offset, const CVector3f& localOffset)
    : mRotation(rotation), mOffset(offset), mLocalOffset(localOffset) {}
#endif

    CMatrix3f mRotation;
    CVector3f mOffset;
    CVector3f mLocalOffset;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    CVector3f mSkinningOffset; // Guessed name
#endif
  };

  CPoseAsTransforms_Linear(int count, int withScale, int withOffsets);
  explicit CPoseAsTransforms_Linear(const CPoseAsQuaternions& pose);

  void AllocateScale();
  void SetUniformScale(bool uniform) { mUniformScale = uniform; } // Guessed name.
  void RotateHierarchy(const CCharLayoutInfo& layout, const CSegId& seg, const CMatrix3f& rotation,
                       int order);
  void SetRotation(const CCharLayoutInfo& layout, const CSegId& seg, const CMatrix3f& rotation);
  void BuildPose(const CCharLayoutInfo& layout, const CJointData_LinearStorage& data);
  // Guessed names
  void SetRotationAndUpdateChildOffsets(const CCharLayoutInfo& layout, const CSegId& seg,
                                        const CMatrix3f& rotation);
  void UpdateVisibility(const CVisibilityAnimationDataReader& data);
  void ClearVisibility();
  const CVector3f& GetSkinningOffset(const CSegId& seg) const;
  const CVector3f& GetScale(const CSegId& seg) const;
  CTransform4f GetTransform(const CSegId& seg);
  const CVector3f& GetOffset(const CSegId& seg) const;
  CMatrix3f GetRotation(const CSegId& seg);
  void AccumulateScaledTransform(const CSegId& seg, CMatrix3f& rotation, float scale) const {
    const CMatrix3f& other = GetTransformMinusOffset(seg);
    rotation.AddScaledMatrix(other, scale);
  }
  const CMatrix3f& GetTransformMinusOffset(const CSegId& seg) const;
  rstl::vector< CElementType >& GetElements() { return mElements; }
  const rstl::vector< CElementType >& GetElements() const { return mElements; }
  const rstl::vector< CVector3f >& GetScales() const { return mScales; } // Guessed name
  bool HasScale() const { return !mScales.empty(); }
  bool HasUniformScale() const { return mUniformScale; }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< uint > GetVisibility() const { return mVisibility; } // Guessed name
#endif

private:
  rstl::vector< CElementType > mElements;
  rstl::vector< CVector3f > mScales;
  rstl::vector< CMatrix3f > mUnscaledRotations;
  rstl::vector< CVector3f > x30_;
  mutable bool mCacheValid : 1; // Guessed name.
  uchar mUniformScale;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< uint > mVisibility; // Guessed name
#endif
};
CHECK_SIZEOF(CPoseAsTransforms_Linear, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x54 : 0x44)
NESTED_CHECK_SIZEOF(CPoseAsTransforms_Linear, CElementType,
                    RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x48 : 0x3c)

#endif // _CPOSEASTRANSFORMS_LINEAR
