#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CSteadyStateAnimInfo.hpp"
#include "Kyoto/Animation/CAnimTreeSequence.hpp"

#include "Kyoto/Animation/CBoolPOINode.hpp"
#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSequenceHelper.hpp"

#include "Kyoto/Animation/CSkeletonEventFilters.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"
#include "Kyoto/Animation/CTreeUtils.hpp"
#include "Kyoto/Animation/IMetaAnim.hpp"
#include "Kyoto/Math/CloseEnough.hpp"
#include "Kyoto/Math/CMatrix3f.hpp"
#include "Kyoto/Math/CTransform4f.hpp"


template < class T >
uint _getPOIList(const CCharAnimTime& time, T* listOut, uint capacity, uint iterator,
                 TPOIFilter filter, rstl::vector< T > stream,
#if RSTL_RETAIL_CORRUPTION
                 const CCharAnimTime& duration,
#endif
                 const CCharAnimTime& curTime) {
  CCharAnimTime curTimeCopy(curTime);
  uint count = stream.size();
  CCharAnimTime tmpTime = curTime + time;
  uint ret = 0;
  uint it = iterator;
  while (it < count) {
    T node(stream[it]);
#if RSTL_RETAIL_CORRUPTION
    if (node.GetTime() >= tmpTime && !close_enough(tmpTime.GetSeconds(), duration.GetSeconds())) {
      break;
    }
#else
    if (node.GetTime() > tmpTime)
      break;
#endif
    if (PassesPOIFilter(node, filter) && node.GetTime() >= curTimeCopy) {
      T adjustedNode = T::CopyNodeMinusStartTime(node, curTimeCopy);
      if (iterator + ret < capacity) {
        listOut[iterator + ret++] = adjustedNode;
      }
    }
    ++it;
  }
  return ret;
}

CAnimTreeSequence::CAnimTreeSequence(const rstl::vector< rstl::rc_ptr< IMetaAnim > >& seq,
                                     const CAnimSysContext& animSys, const rstl::string& name)
: CAnimTreeSingleChild(
      seq[0]->GetAnimationTree(animSys, CMetaAnimTreeBuildOrders::NoSpecialOrders()), name)
, mAnimCtx(animSys)
, mSequence(seq)
, mCurIdx(0)
, mFundamentals(CSequenceHelper(seq, animSys).ComputeSequenceFundamentals())
, mCurTime(0.f) {}

CAnimTreeSequence::CAnimTreeSequence(const rstl::ncrc_ptr< CAnimTreeNode >& curNode,
                                     const rstl::vector< rstl::rc_ptr< IMetaAnim > >& metaAnims,
                                     const CAnimSysContext& animSys, int curIdx,
                                     const rstl::string& name,
                                     const CSequenceFundamentals& fundamentals,
                                     const CCharAnimTime& time)
: CAnimTreeSingleChild(curNode, name)
, mAnimCtx(animSys)
, mSequence(metaAnims)
, mCurIdx(curIdx)
, mFundamentals(fundamentals)
, mCurTime(time) {
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  mChild->VGetTimeRemaining();
#endif
}

SAdvancementResults CAnimTreeSequence::VAdvanceView(const CCharAnimTime& dt) {

  CCharAnimTime totalDelta(0.f);
  CVector3f posDelta(0.f, 0.f, 0.f);
  CQuaternion rotDelta = CQuaternion::NoRotation();

  rstl::ncrc_ptr< CAnimTreeNode > curChild(mChild);
  int seqSize = mSequence.size();

  if (mCurIdx >= seqSize && curChild->VGetTimeRemaining().EqualsZero()) {
    mFundamentals = CSequenceHelper(mSequence, mAnimCtx).ComputeSequenceFundamentals();
    mCurIdx = 0;
    mCurTime = CCharAnimTime::ZeroFlat();
    rstl::ncrc_ptr< CAnimTreeNode > newChild = CTreeUtils::GetTransitionTree(
        curChild,
        mSequence[mCurIdx]->GetAnimationTree(mAnimCtx, CMetaAnimTreeBuildOrders::NoSpecialOrders()),
        mAnimCtx);
    mChild = newChild;
    curChild = mChild;
  }

  CCharAnimTime remTime = dt;
  while (remTime.GreaterThanZero() && mCurIdx < seqSize) {
    CCharAnimTime chRem = curChild->VGetTimeRemaining();
    if (chRem.EqualsZero()) {
      ++mCurIdx;
      if (mCurIdx < seqSize) {
        rstl::ncrc_ptr< CAnimTreeNode > newChild = CTreeUtils::GetTransitionTree(
            curChild,
            mSequence[mCurIdx]->GetAnimationTree(mAnimCtx,
                                                 CMetaAnimTreeBuildOrders::NoSpecialOrders()),
            mAnimCtx);
        mChild = newChild;
      }
    }
    curChild = mChild;
    if (mCurIdx < seqSize) {
      SAdvancementResults res = curChild->VAdvanceView(remTime);

      rstl::optional_object< rstl::ownership_transfer< IAnimReader > > simp =
          curChild->Simplified();
      if (simp) {
        curChild = Cast(*simp);
        mChild = curChild;
        curChild = mChild;
      }
      CCharAnimTime prevRemTime = remTime;
      remTime = res.mRemTime;
      totalDelta += prevRemTime - remTime;
      const CAdvancementDeltas& deltas = res.mDeltas;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      rotDelta *= deltas.mRotDelta;
      const CMatrix3f rotation = deltas.mRotDelta.BuildTransform();
      posDelta += rotation * deltas.mPosDelta;
#else
      posDelta += deltas.mPosDelta;
      rotDelta *= deltas.mRotDelta;
#endif
    }
  }

  mCurTime += totalDelta;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CTransform4f rotation = rotDelta.BuildTransform4f();
  return SAdvancementResults(dt - totalDelta,
                             CAdvancementDeltas(rotation.TransposeRotate(posDelta), rotDelta));
#else
  return SAdvancementResults(dt - totalDelta, CAdvancementDeltas(posDelta, rotDelta));

#endif
}

CCharAnimTime CAnimTreeSequence::VGetTimeRemaining() const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CCharAnimTime remaining = mChild->GetTimeRemaining();
  remaining += mFundamentals.GetSteadyStateAnimInfo().GetDurationFromIndex(mCurIdx + 1);
  return remaining;
#else
  if (mCurIdx == mSequence.size() - 1) {
    return mChild->GetTimeRemaining();
  }
  CCharAnimTime dur = mFundamentals.GetSteadyStateAnimInfo().GetDuration();
  return dur - mCurTime;
#endif
}

CSteadyStateAnimInfo CAnimTreeSequence::VGetSteadyStateAnimInfo() const {
  return mFundamentals.GetSteadyStateAnimInfo();
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeSequence::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                        uint capacity, uint iterator, TPOIFilter filter) const {
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetBoolPointsOfInterest(), mCurTime);
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeSequence::VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut,
                                         uint capacity, uint iterator, TPOIFilter filter) const {
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetInt32PointsOfInterest(), mCurTime);
}
#endif

uint CAnimTreeSequence::VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
#endif
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetParticlePointsOfInterest(),
#if RSTL_RETAIL_CORRUPTION
                     mFundamentals.GetSteadyStateAnimInfo().GetDuration(),
#endif
                     mCurTime);
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeSequence::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                         uint capacity, uint iterator, TPOIFilter filter) const {
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetSoundPointsOfInterest(), mCurTime);
}
#endif

rstl::ownership_transfer< IAnimReader > CAnimTreeSequence::VClone() const {
  return rs_new_line(293) CAnimTreeSequence(Cast(mChild->Clone()), mSequence, mAnimCtx, mCurIdx,
                                            mName, mFundamentals, mCurTime);
}

rstl::ncrc_ptr< CAnimTreeNode > CAnimTreeSequence::VGetBestUnblendedChild() const {
  rstl::ncrc_ptr< CAnimTreeNode > ch = mChild->GetBestUnblendedChild();
  if (ch)
    return rs_new_line(308) CAnimTreeSequence(Cast(ch->Clone()), mSequence, mAnimCtx, mCurIdx,
                                              mName, mFundamentals, mCurTime);
  return ch;
}

bool CAnimTreeSequence::VSupportsReverseView() const { return false; }

CAnimTreeEffectiveContribution CAnimTreeSequence::VGetContributionOfHighestInfluence() const {
  return mChild->GetContributionOfHighestInfluence();
}

rstl::string CAnimTreeSequence::CreatePrimitiveName(const rstl::vector< rstl::string >& names) {
  return rstl::string_l("");
}

#if RSTL_RETAIL_CORRUPTION
CAnimTreeNode::TPrunedTransition CAnimTreeSequence::VPruneTransition(CAnimTreeNode*) {
  return mChild->VPruneTransition(this);
}

CCharAnimTime CAnimTreeSequence::VGetCurrentTime() const {
  return mCurTime;
}

void CAnimTreeSequence::VSetPhase(float phase) {
  const float duration = mFundamentals.GetSteadyStateAnimInfo().GetDurationFromIndex(0).GetSeconds();
  const float target = phase * duration;
  const float current = mCurTime.GetSeconds();
  CCharAnimTime remaining(current < target ? target - current : target + (duration - current));
  while (remaining.GreaterThanZero()) {
    remaining = CAnimTreeSequence::VAdvanceView(remaining).GetRemainder();
  }
}

float CAnimTreeSequence::VGetPhase() const {
  const float duration = mFundamentals.GetSteadyStateAnimInfo().GetDurationFromIndex(0).GetSeconds();
  return duration > 0.f ? rstl::min_val(1.f, rstl::max_val(0.f, mCurTime.GetSeconds() / duration))
                        : 0.f;
}

uint CAnimTreeSequence::VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut,
                                              uint capacity, uint iterator, TPOIFilter filter) const {
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetAssetSoundPointsOfInterest(),
                     mFundamentals.GetSteadyStateAnimInfo().GetDuration(), mCurTime);
}

uint CAnimTreeSequence::VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut,
                                         uint capacity, uint iterator, TPOIFilter filter) const {
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetAssetPointsOfInterest(),
                     mFundamentals.GetSteadyStateAnimInfo().GetDuration(), mCurTime);
}
#endif
