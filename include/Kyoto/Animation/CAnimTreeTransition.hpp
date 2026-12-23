#ifndef _CANIMTREETRANSITION
#define _CANIMTREETRANSITION
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimTreeTweenBase.hpp"
#include "Kyoto/Animation/CPOINode.hpp"

class CAnimTreeTransition : public CAnimTreeTweenBase {
public:
  CAnimTreeTransition(const bool characterSpaceBlend, const rstl::ncrc_ptr< CAnimTreeNode >& a,
                      const rstl::ncrc_ptr< CAnimTreeNode >& b, const CCharAnimTime& duration,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                      int blendCurve,
#endif
                      const bool runA, RSTL_PRIME1_CONST int flags, const rstl::string& name);
  CAnimTreeTransition(const bool characterSpaceBlend, const rstl::ncrc_ptr< CAnimTreeNode >& a,
                      const rstl::ncrc_ptr< CAnimTreeNode >& b, const CCharAnimTime& duration,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                      int blendCurve,
#endif
                      const CCharAnimTime& timeInTrans, const bool runA,
                      RSTL_KYOTO_SCALAR_PARAM_CONST bool loopA, RSTL_PRIME1_CONST int flags,
                      const rstl::string& name, RSTL_PRIME1_CONST bool initialized);
#if !RSTL_PRIME1

  // IAnimReader
#endif

  ~CAnimTreeTransition() override;
  SAdvancementResults VAdvanceView(const CCharAnimTime& time) override;

  CCharAnimTime VGetTimeRemaining() const override;
  CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const override;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const override;
  uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                           uint iterator, TPOIFilter filter) const override;
  uint VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
  uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut, uint capacity,
                             uint iterator, TPOIFilter filter) const override;
  uint VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#endif
  rstl::ownership_transfer< IAnimReader > VClone() const override;
  rstl::optional_object< rstl::ownership_transfer< IAnimReader > > VSimplified() override;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                             const CCharAnimTime& startOffset) const override;
#endif
  // CAnimTreeNode
  rstl::rc_ptr< CAnimTreeNode > VGetBestUnblendedChild() const override;
  // CAnimTreeTweenBase
  void SetBlendingWeight(float weight) override;
  rstl::optional_object< rstl::ownership_transfer< IAnimReader > > VReverseSimplified() override;
  float VGetBlendingWeight() const override;

  static rstl::string CreatePrimitiveName(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                          const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                          RSTL_PRIME1_CONST float duration);

private:
  rstl::pair< CCharAnimTime, CAdvancementDeltas >

  AdvanceViewForTransitionalPeriod(const CCharAnimTime& time);
  // Guessed name.
  static uint GetLoopPOIHash();

  CCharAnimTime mTransDur;
  CCharAnimTime mTimeInTrans;
  const bool mRunA;
  bool mLoopA;
  bool mInitialized;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  // Guessed name.
  int mBlendCurve;
#endif
};
CHECK_CHILD_SIZEOF(CAnimTreeTransition, CAnimTreeTweenBase,
                   RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x18 : 0x14)

#endif // _CANIMTREETRANSITION
