#ifndef _CANIMTREESINGLECHILD
#define _CANIMTREESINGLECHILD
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimTreeNode.hpp"

class CAnimTreeSingleChild : public CAnimTreeNode {
public:
  CAnimTreeSingleChild(const rstl::ncrc_ptr< CAnimTreeNode >& child, const rstl::string& name)
  : CAnimTreeNode(name), mChild(child) {}

  // IAnimReader
  ~CAnimTreeSingleChild() override {}
  SAdvancementResults VAdvanceView(const CCharAnimTime& time) override;

#if RSTL_RETAIL_CORRUPTION
  CCharAnimTime VGetCurrentTime() const override;
  SAdvancementResults VGetRootAdvancementResults(const CCharAnimTime& time,
                                                 const CCharAnimTime& startOffset) const override;
  float VGetPhase() const override;
#endif
  CCharAnimTime VGetTimeRemaining() const override;
  bool VHasOffset(const CSegId& seg) const override;
  CVector3f VGetOffset(const CSegId& seg) const override;
  CQuaternion VGetRotation(const CSegId& seg) const override;
#if !RSTL_RETAIL_CORRUPTION
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const override;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut, uint capacity,
                             uint iterator, TPOIFilter filter) const override;
  uint VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
  const CVisibilityAnimationDataReader* VGetVisibilityDataAtCurrentTime() const override;
  const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtTime(const CCharAnimTime& time) const override;
  uint VGetNumDirectChildren() const override;
  rstl::rc_ptr< CAnimTreeNode > VGetDirectChild(uint index) const override;
#else
  uint VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
  s32 VGetInt32POIState(TPOIName name) const override;
#endif
  uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                           uint iterator, TPOIFilter filter) const override;

#if !RSTL_RETAIL_CORRUPTION
  uint VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#endif
#if !RSTL_RETAIL_CORRUPTION
  bool VGetBoolPOIState(TPOIName name) const override;
#endif
  CParticleData::EParentedMode VGetParticlePOIState(TPOIName name) const override;

  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                           const CCharAnimTime& time) const override;
#if !RSTL_PRIME1
  void VGetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& data,
                            const CCharAnimTime& time) const override;
  void VGetJointData_Linear(const CCharLayoutInfo& layout,
                            CJointData_LinearStorage& data) const override;
#endif
  void VSetPhase(float phase) override;
  SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                             const CCharAnimTime& startOffset) const override;

  // CAnimTreeNode
  uint Depth() const override { return mChild->Depth() + 1; }

  uint VGetNumChildren() const override;
  void VGetWeightedReaders(
      float weight,
      rstl::reserved_vector< rstl::pair< float, IAnimReader* >, 16 >& out) const override;

  void ReplaceChild(const rstl::ncrc_ptr< CAnimTreeNode >& child) { mChild = child; }

protected:
  rstl::ncrc_ptr< CAnimTreeNode > mChild;
};
CHECK_CHILD_SIZEOF(CAnimTreeSingleChild, CAnimTreeNode,
                   RSTL_KYOTO_ANIMATION_ASSET_SETS             ? 0x8
                   : (RSTL_PRIME1 && RSTL_VERSION < RSTL_R3IJ) ? 0x4
                                                               : 0x8)

#endif // _CANIMTREESINGLECHILD
