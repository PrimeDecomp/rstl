#ifndef _CANIMTREETWEENBASE
#define _CANIMTREETWEENBASE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimTreeDoubleChild.hpp"

class CAnimTreeTweenBase : public CAnimTreeDoubleChild {
  static s32 sAdvancementDepth;

public:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  enum { kBlendRoot_Offset = 1, kBlendRoot_Rotation = 2 };
  // Guessed name; whether the pose blends the channel rather than taking the right child's.
  bool BlendsChannel(int channel) const { return mFlags & channel; }
#else
  static const int kBlendRoot_Offset;
  static const int kBlendRoot_Rotation;
  bool BlendsChannel(int) const { return true; }
#endif
  CAnimTreeTweenBase(const bool characterSpaceBlend, const rstl::ncrc_ptr< CAnimTreeNode >& a,
                     const rstl::ncrc_ptr< CAnimTreeNode >& b, int flags, const rstl::string& name);

  // IAnimReader
  ~CAnimTreeTweenBase() override;
  bool VHasOffset(const CSegId& seg) const override;
  CVector3f VGetOffset(const CSegId& seg) const override;
  CQuaternion VGetRotation(const CSegId& seg) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                           const CCharAnimTime& time) const override;
#if !RSTL_PRIME1
  void VGetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& data,
                            const CCharAnimTime& time) const override;
  void VGetJointData_Linear(const CCharLayoutInfo& layout,
                            CJointData_LinearStorage& data) const override;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CVisibilityAnimationDataReader* VGetVisibilityDataAtCurrentTime() const override;
  const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtTime(const CCharAnimTime& time) const override;
#endif
  rstl::optional_object< rstl::ownership_transfer< IAnimReader > > VSimplified() override;

  // CAnimTreeNode
  void VGetWeightedReaders(
      float weight,
      rstl::reserved_vector< rstl::pair< float, IAnimReader* >, 16 >& out) const override;

  // CAnimTreeDoubleChild
  float VGetRightChildWeight() const override;

  virtual void SetBlendingWeight(float weight) = 0;
  virtual rstl::optional_object< rstl::ownership_transfer< IAnimReader > > VReverseSimplified();
  virtual float VGetBlendingWeight() const = 0;

  float GetBlendingWeight() const;
  bool CharacterSpaceBlend() const { return mCharacterSpaceBlend != 0; }
  int GetBlendRoot() const { return mFlags; }

  static bool ShouldCullTree();
  static void IncAdvancementDepth() { ++sAdvancementDepth; }
  static void DecAdvancementDepth() { --sAdvancementDepth; }

protected:
  int mFlags;
  s32 mCharacterSpaceBlend : 1;
#if NONMATCHING
  u32 mCullSelector : 2;
#else
  s32 mCullSelector : 2;
#endif

private:
  // Guessed names: common implementations of the timed and current-pose virtuals.
  void BlendSegData(const CCharLayoutInfo& layout, CJointData_LinearStorage& data,
                    rstl::optional_object< CCharAnimTime > time) const;
  void BlendSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                            rstl::optional_object< CCharAnimTime > time) const;
};
CHECK_CHILD_SIZEOF(CAnimTreeTweenBase, CAnimTreeDoubleChild, 0x8)

#endif // _CANIMTREETWEENBASE
