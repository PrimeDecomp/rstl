#ifndef _CANIMTREESEQUENCE
#define _CANIMTREESEQUENCE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimSysContext.hpp"
#include "Kyoto/Animation/CAnimTreeSingleChild.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Animation/CSequenceHelper.hpp"
#include "Kyoto/Animation/CSequenceFundamentals.hpp"

#include "rstl/rc_ptr.hpp"
#include "rstl/vector.hpp"

class IMetaAnim;

class CAnimTreeSequence : public CAnimTreeSingleChild {
public:
  CAnimTreeSequence(const rstl::vector< rstl::rc_ptr< IMetaAnim > >& seq,
                   const CAnimSysContext& animSys, const rstl::string& name);
  CAnimTreeSequence(const rstl::ncrc_ptr< CAnimTreeNode >& curNode,
                   const rstl::vector< rstl::rc_ptr< IMetaAnim > >& metaAnims,
                   const CAnimSysContext& animSys, int curIdx, const rstl::string& name,
                   const CSequenceFundamentals& fundamentals, const CCharAnimTime& time);

  // IAnimReader
  SAdvancementResults VAdvanceView(const CCharAnimTime& dt) override;

#if RSTL_RETAIL_CORRUPTION
  CCharAnimTime VGetCurrentTime() const override;
  float VGetPhase() const override;
  void VSetPhase(float phase) override;
  uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut,
                         uint capacity, uint iterator, TPOIFilter filter) const override;
  uint VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut,
                         uint capacity, uint iterator, TPOIFilter filter) const override;
#endif
  CCharAnimTime VGetTimeRemaining() const override;
  CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const override;
#if !RSTL_RETAIL_CORRUPTION
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const override;
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#endif

  uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                           uint iterator, TPOIFilter filter) const override;
#if !RSTL_RETAIL_CORRUPTION
  uint VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#endif
  rstl::ownership_transfer< IAnimReader > VClone() const override;

  // CAnimTreeNode
#if RSTL_RETAIL_CORRUPTION
  TPrunedTransition VPruneTransition(CAnimTreeNode* parent) override;
#endif
  CAnimTreeEffectiveContribution VGetContributionOfHighestInfluence() const override;
  rstl::ncrc_ptr< CAnimTreeNode > VGetBestUnblendedChild() const override;

  virtual bool VSupportsReverseView() const;
  static rstl::string CreatePrimitiveName(const rstl::vector< rstl::string >& names);

private:
  CAnimSysContext mAnimCtx;
  rstl::vector< rstl::rc_ptr< IMetaAnim > > mSequence;
  int mCurIdx;
  CSequenceFundamentals mFundamentals;
  CCharAnimTime mCurTime;
};
CHECK_CHILD_SIZEOF(CAnimTreeSequence, CAnimTreeSingleChild,
                   RSTL_RETAIL_CORRUPTION ? 0x7c
                   : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0xc0
                   : RSTL_PRIME1                   ? 0x84
                                                   : (RSTL_VERSION >= RSTL_R32J ? 0x78 : 0x8c))

#endif // _CANIMTREESEQUENCE
