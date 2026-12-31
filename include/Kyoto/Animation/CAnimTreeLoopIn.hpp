#ifndef _CANIMTREELOOPIN
#define _CANIMTREELOOPIN
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimSysContext.hpp"
#include "Kyoto/Animation/CAnimTreeSingleChild.hpp"
#include "Kyoto/Animation/CSequenceFundamentals.hpp"

class CAnimTreeLoopIn : public CAnimTreeSingleChild {
public:
  // IAnimReader
  ~CAnimTreeLoopIn() override {}
  SAdvancementResults VAdvanceView(const CCharAnimTime& time) override;

#if RSTL_RETAIL_CORRUPTION
  CCharAnimTime VGetCurrentTime() const override;
  uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut,
                         uint capacity, uint iterator, TPOIFilter filter) const override;
#endif
  CCharAnimTime VGetTimeRemaining() const override;
  CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const override;
#if !RSTL_RETAIL_CORRUPTION
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const override;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CVisibilityAnimationDataReader* VGetVisibilityDataAtCurrentTime() const override;
  const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtTime(const CCharAnimTime& time) const override;
#else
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
  rstl::optional_object< rstl::ownership_transfer< IAnimReader > > VSimplified() override;
  // CAnimTreeNode
#if RSTL_RETAIL_CORRUPTION
  bool VCanPruneTransitionTo(const rstl::rc_ptr< CAnimTreeNode >& child) const override;
  TPrunedTransition VPruneTransition(CAnimTreeNode* parent) override;
#endif
  CAnimTreeEffectiveContribution VGetContributionOfHighestInfluence() const override;
  rstl::ncrc_ptr< CAnimTreeNode > VGetBestUnblendedChild() const override;
  virtual bool VSupportsReverseView() const;

  CAnimTreeLoopIn(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                  const rstl::ncrc_ptr< CAnimTreeNode >& b,
                  const rstl::ncrc_ptr< CAnimTreeNode >& c, const CAnimSysContext& animCtx,
                  const rstl::string& name);
  CAnimTreeLoopIn(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                  const rstl::ncrc_ptr< CAnimTreeNode >& b, RSTL_ECHOES_CONST bool didLoopIn,
                  const CAnimSysContext& animCtx, const rstl::string& name,
                  const CSequenceFundamentals& fundamentals, const CCharAnimTime& time);

  static rstl::string CreatePrimitiveName(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                          const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                          const rstl::ncrc_ptr< CAnimTreeNode >& c);

private:
  rstl::ncrc_ptr< CAnimTreeNode > mNextAnim;
  bool mDidLoopIn;
  CAnimSysContext mAnimCtx;
  CSequenceFundamentals mFundamentals;
  CCharAnimTime mCurTime;
};
CHECK_CHILD_SIZEOF(CAnimTreeLoopIn, CAnimTreeSingleChild,
                   RSTL_RETAIL_CORRUPTION ? 0x78
                   : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0xb8
                   : RSTL_PRIME1                   ? 0x78
                                                   : (RSTL_VERSION >= RSTL_R32J ? 0x74 : 0x84))

#endif // _CANIMTREELOOPIN
