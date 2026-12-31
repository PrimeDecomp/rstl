#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CMetaTransPhaseTrans.hpp"
#include "Kyoto/Animation/CAnimTreeTimeScale.hpp"
#include "Kyoto/Animation/CAnimTreeTransition.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/COutputStream.hpp"

CMetaTransPhaseTrans::CMetaTransPhaseTrans(CInputStream& in)
#if RSTL_RETAIL_CORRUPTION
: x4_(in.ReadLong())
, mTransDur(in.Get< CCharAnimTime >())
#else
: mTransDur(in.Get< CCharAnimTime >())
#endif
, mCharacterSpaceBlend(in.ReadBool())
, mRunA(in.ReadBool())
#if RSTL_RETAIL_CORRUPTION
, mLoopA(in.ReadBool())
#endif
, mFlags(in.ReadLong()) {}

#if !RSTL_KYOTO_INLINE_TIMESCALE_CTOR
CAnimTreeTimeScale::CAnimTreeTimeScale(
    const rstl::ncrc_ptr< CAnimTreeNode >& node,
    const rstl::ownership_transfer< IVaryingAnimationTimeScale >& timeScale,
    const CCharAnimTime& time, const rstl::string& name)
: CAnimTreeSingleChild(node, name)
, mTimeScale(timeScale)
, mCurAccelTime(0.f)
, mTargetAccelTime(time)
, mInitialTime(node->GetSteadyStateAnimInfo().GetDuration() - node->GetTimeRemaining()) {}
#endif

rstl::ncrc_ptr< CAnimTreeNode >
CMetaTransPhaseTrans::VGetTransitionTree(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                         const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                         const CAnimSysContext& animSys) const {
  CSteadyStateAnimInfo infoA = a->GetContributionOfHighestInfluence().GetSteadyStateAnimInfo();
  CCharAnimTime durationA = infoA.GetDuration();
  CSteadyStateAnimInfo infoB = b->GetContributionOfHighestInfluence().GetSteadyStateAnimInfo();
  CCharAnimTime durationB = infoB.GetDuration();
  float scaleA = durationA / durationB;
  float scaleB = durationB / durationA;
  CAnimTreeEffectiveContribution contribution = a->GetContributionOfHighestInfluence();
  rstl::optional_object< float > phase = contribution.GetPhase();
  b->VSetPhase(*phase);
  rstl::ownership_transfer< IVaryingAnimationTimeScale > timeScaleA =
      rs_new_line(87) CLinearAnimationTimeScale(CCharAnimTime::ZeroFlat(), 1.f, mTransDur, scaleA);
  rstl::ownership_transfer< IVaryingAnimationTimeScale > timeScaleB =
      rs_new_line(92) CLinearAnimationTimeScale(CCharAnimTime::ZeroFlat(), scaleB, mTransDur, 1.f);
  rstl::ncrc_ptr< CAnimTreeNode > treeA = rs_new_line(97) CAnimTreeTimeScale(
      a, timeScaleA, mTransDur, CAnimTreeTimeScale::CreatePrimitiveName(a, 1.f, mTransDur, scaleA));
  rstl::ncrc_ptr< CAnimTreeNode > treeB = rs_new_line(105) CAnimTreeTimeScale(
      b, timeScaleB, mTransDur, CAnimTreeTimeScale::CreatePrimitiveName(b, scaleB, mTransDur, 1.f));
  return rs_new_line(114) CAnimTreeTransition(
      mCharacterSpaceBlend, treeA, treeB, mTransDur,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      0,
#endif
      mRunA,
#if RSTL_RETAIL_CORRUPTION
      mLoopA,
#endif
      mFlags,
      CAnimTreeTransition::CreatePrimitiveName(treeA, treeB, mTransDur.GetSeconds()));
}

void CMetaTransPhaseTrans::WriteTransData(COutputStream& out) const {
#if RSTL_RETAIL_CORRUPTION
  out.WriteLong(x4_);
#endif
  mTransDur.PutTo(out);
  out.WriteChar(mCharacterSpaceBlend ? 1 : 0);
  out.WriteChar(mRunA ? 1 : 0);
#if RSTL_RETAIL_CORRUPTION
  out.WriteChar(mLoopA ? 1 : 0);
#endif
  out.WriteLong(mFlags);
}

