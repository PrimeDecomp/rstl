#ifndef _CANIMTREEDOUBLECHILD
#define _CANIMTREEDOUBLECHILD
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimTreeNode.hpp"
#include "rstl/math.hpp"

class CAnimTreeDoubleChild : public CAnimTreeNode {
public:
  class CDoubleChildAdvancementResult {
  public:
    CDoubleChildAdvancementResult(const CCharAnimTime& trueAdvancement,
                                  const CAdvancementDeltas& leftDeltas,
                                  const CAdvancementDeltas& rightDeltas);
    const CCharAnimTime& GetTrueAdvancement() const { return mTrueAdvancement; }
    const CAdvancementDeltas& GetLeftAdvancementDeltas() const { return mLeftDeltas; }
    const CAdvancementDeltas& GetRightAdvancementDeltas() const { return mRightDeltas; }

  private:
    CCharAnimTime mTrueAdvancement;
    CAdvancementDeltas mLeftDeltas;
    CAdvancementDeltas mRightDeltas;
  };

  CAnimTreeDoubleChild(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                       const rstl::ncrc_ptr< CAnimTreeNode >& b, const rstl::string& name);
  // IAnimReader
  ~CAnimTreeDoubleChild() override;
  SAdvancementResults VAdvanceView(const CCharAnimTime& time) override;

#if RSTL_RETAIL_CORRUPTION
  SAdvancementResults VGetRootAdvancementResults(const CCharAnimTime& time,
                                                 const CCharAnimTime& startOffset) const override;
  float VGetPhase() const override;
#endif
#if !RSTL_RETAIL_CORRUPTION
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const override;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut, uint capacity,
                             uint iterator, TPOIFilter filter) const override;
  uint VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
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
  void VSetPhase(float phase) override;
  SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                             const CCharAnimTime& startOffset) const override;

  // CAnimTreeNode
  uint Depth() const override { return rstl::max_val(mA->Depth(), mB->Depth()) + 1; }
  CAnimTreeEffectiveContribution VGetContributionOfHighestInfluence() const override;
  uint VGetNumChildren() const override;
  rstl::ncrc_ptr< CAnimTreeNode > VGetBestUnblendedChild() const override;
  void VGetWeightedReaders(
      float weight,
      rstl::reserved_vector< rstl::pair< float, IAnimReader* >, 16 >& out) const override;

  virtual float VGetRightChildWeight() const = 0;
  void ReplaceLeftChild(const rstl::ncrc_ptr< CAnimTreeNode >& child) { mA = child; }
  void ReplaceRightChild(const rstl::ncrc_ptr< CAnimTreeNode >& child) { mB = child; }

  float GetLeftChildWeight() const { return 1.f - VGetRightChildWeight(); }
  float GetRightChildWeight() const { return VGetRightChildWeight(); }

  const rstl::rc_ptr< CAnimTreeNode >& GetLeftChild() const { return mA; }
  const rstl::rc_ptr< CAnimTreeNode >& GetRightChild() const { return mB; }

protected:
  CDoubleChildAdvancementResult AdvanceViewBothChildren(const CCharAnimTime& time, bool runLeft,
                                                        bool loopLeft);

  rstl::ncrc_ptr< CAnimTreeNode > mA;
  rstl::ncrc_ptr< CAnimTreeNode > mB;
};
CHECK_CHILD_SIZEOF(CAnimTreeDoubleChild, CAnimTreeNode,
                   RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x10
                   : RSTL_PRIME1                   ? (RSTL_VERSION >= RSTL_R3IJ ? 0xc : 0x8)
                                                   : 0x10)

#endif // _CANIMTREEDOUBLECHILD
