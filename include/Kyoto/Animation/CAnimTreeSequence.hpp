#ifndef _CANIMTREESEQUENCE
#define _CANIMTREESEQUENCE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimSysContext.hpp"
#include "Kyoto/Animation/CAnimTreeSingleChild.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CSequenceHelper.hpp"
#endif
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

  CCharAnimTime VGetTimeRemaining() const override;
  CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const override;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                       uint iterator, const CSegIdMaskMap& mask) const override;
  uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                           uint iterator, const CSegIdMaskMap& mask) const override;
  uint VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                        uint iterator, const CSegIdMaskMap& mask) const override;
#else
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                      uint iterator, int) const override;
  uint VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                       uint iterator, int) const override;
  uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                          uint iterator, int) const override;
  uint VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                       uint iterator, int) const override;
#endif
  rstl::ownership_transfer< IAnimReader > VClone() const override;

  // CAnimTreeNode
  CAnimTreeEffectiveContribution VGetContributionOfHighestInfluence() const override;
  rstl::rc_ptr< CAnimTreeNode > VGetBestUnblendedChild() const override;

  virtual bool VSupportsReverseView() const;
  static rstl::string CreatePrimitiveName(const rstl::vector< rstl::string >& names);

private:
  CAnimSysContext mAnimCtx;
  rstl::vector< rstl::rc_ptr< IMetaAnim > > mSequence;
  int mCurIdx;
  CSequenceFundamentals mFundamentals;
  CCharAnimTime mCurTime;
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CAnimTreeSequence, 0xdc)
#else
CHECK_CHILD_SIZEOF(CAnimTreeSequence, CAnimTreeSingleChild, RSTL_PRIME1 ? 0x84 : (RSTL_VERSION >= RSTL_R32J ? 0x78 : 0x8c))
#endif

#endif // _CANIMTREESEQUENCE
