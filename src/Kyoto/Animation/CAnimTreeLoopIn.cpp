#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimTreeLoopIn.hpp"

#include "Kyoto/Animation/CSequenceHelper.hpp"
#include "Kyoto/Animation/CSkeletonEventFilters.hpp"
#include "Kyoto/Animation/CTreeUtils.hpp"
#include "Kyoto/Math/CloseEnough.hpp"

template < class T >
uint _getPOIList(const CCharAnimTime& time, T* listOut, uint capacity, uint iterator,
                 TPOIFilter filter, const rstl::vector< T >& stream,
#if RSTL_RETAIL_CORRUPTION
                 const CCharAnimTime& duration,
#endif
                 const CCharAnimTime& curTime) {
  uint ret = 0;
  CCharAnimTime curTimeCopy(curTime);
  uint count = stream.size();
  CCharAnimTime tmpTime = curTime + time;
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
      if (iterator + ret < capacity) {
        T adjustedNode = T::CopyNodeMinusStartTime(node, curTimeCopy);
        listOut[iterator + ret] = adjustedNode;
        ++ret;
      }
    }
    ++it;
  }
  return ret;
}

CAnimTreeLoopIn::CAnimTreeLoopIn(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                 const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                 const rstl::ncrc_ptr< CAnimTreeNode >& c,
                                 const CAnimSysContext& animCtx, const rstl::string& name)
: CAnimTreeSingleChild(CTreeUtils::GetTransitionTree(a, c, animCtx
#if RSTL_KYOTO_TRANSITION_PHASE_CONVERSION
                                                     ,
                                                     false
#endif
                                                     ),
                       name)
, mNextAnim(b)
, mDidLoopIn(false)
, mAnimCtx(animCtx)
, mFundamentals(CSequenceHelper(mChild, mNextAnim, animCtx).ComputeSequenceFundamentals())
, mCurTime(0.f) {
}

CAnimTreeLoopIn::CAnimTreeLoopIn(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                 const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                 RSTL_ECHOES_CONST bool didLoopIn, const CAnimSysContext& animCtx,
                                 const rstl::string& name,
                                 const CSequenceFundamentals& fundamentals,
                                 const CCharAnimTime& time)
: CAnimTreeSingleChild(a, name)
, mNextAnim(b)
, mDidLoopIn(didLoopIn)
, mAnimCtx(animCtx)
, mFundamentals(fundamentals)
, mCurTime(time) {}

SAdvancementResults CAnimTreeLoopIn::VAdvanceView(const CCharAnimTime& dt) {

  rstl::ncrc_ptr< CAnimTreeNode > origChild = mChild;
  SAdvancementResults res = origChild->AdvanceView(dt);

  CCharAnimTime remainder = res.GetRemainder();
  mCurTime += dt - remainder;
  CCharAnimTime remTime = origChild->GetTimeRemaining();
  if ((close_enough(remTime.GetSeconds(), 0.f) ||
       close_enough(dt.GetSeconds() - remainder.GetSeconds(), 0.f)) &&
      !mDidLoopIn) {
    rstl::ncrc_ptr< CAnimTreeNode > newChild =
        CTreeUtils::GetTransitionTree(origChild, mNextAnim, mAnimCtx
#if RSTL_KYOTO_TRANSITION_PHASE_CONVERSION
                                      ,
                                      false
#endif
        );
    ReplaceChild(newChild);
    mDidLoopIn = true;
  }
  return res;
}

CCharAnimTime CAnimTreeLoopIn::VGetTimeRemaining() const {
  CCharAnimTime duration = mFundamentals.GetSteadyStateAnimInfo().GetDuration();
  return duration - mCurTime;
}

CSteadyStateAnimInfo CAnimTreeLoopIn::VGetSteadyStateAnimInfo() const {
  return mFundamentals.GetSteadyStateAnimInfo();
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeLoopIn::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                      uint capacity, uint iterator, TPOIFilter filter) const {
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetBoolPointsOfInterest(), mCurTime);
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeLoopIn::VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut,
                                       uint capacity, uint iterator, TPOIFilter filter) const {
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetInt32PointsOfInterest(), mCurTime);
}
#endif

uint CAnimTreeLoopIn::VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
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
uint CAnimTreeLoopIn::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                       uint capacity, uint iterator, TPOIFilter filter) const {
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetSoundPointsOfInterest(), mCurTime);
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
const CVisibilityAnimationDataReader* CAnimTreeLoopIn::VGetVisibilityDataAtCurrentTime() const {
  return mChild->GetVisibilityDataAtCurrentTime();
}

const CVisibilityAnimationDataReader*
CAnimTreeLoopIn::VGetVisibilityDataAtTime(const CCharAnimTime& time) const {
  return mChild->GetVisibilityDataAtTime(time);
}
#endif

rstl::ownership_transfer< IAnimReader > CAnimTreeLoopIn::VClone() const {
  return rs_new_line(255) CAnimTreeLoopIn(Cast(mChild->Clone()),
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                                          Cast(mNextAnim->Clone()),
#else
                                          mNextAnim,
#endif
                                          mDidLoopIn, mAnimCtx, mName, mFundamentals, mCurTime);
}

rstl::ncrc_ptr< CAnimTreeNode > CAnimTreeLoopIn::VGetBestUnblendedChild() const {
  rstl::ncrc_ptr< CAnimTreeNode > child = mChild->GetBestUnblendedChild();
  if (child)
    return rs_new_line(272) CAnimTreeLoopIn(Cast(child->Clone()), mNextAnim, mDidLoopIn, mAnimCtx,
                                            mName, mFundamentals, mCurTime);
  return child;
}

rstl::optional_object< rstl::ownership_transfer< IAnimReader > > CAnimTreeLoopIn::VSimplified() {
  CCharAnimTime remTime = mChild->GetTimeRemaining();
  if (remTime.GreaterThanZero() && !close_enough(remTime.GetSeconds(), 0.f)) {
    rstl::ncrc_ptr< CAnimTreeNode > child = mChild;
    rstl::optional_object< rstl::ownership_transfer< IAnimReader > > simp = child->Simplified();
    if (simp)
      ReplaceChild(Cast(*simp));
  } else if (mDidLoopIn) {
    if (mChild->GetTimeRemaining().EqualsZero()) {
      return mChild->Clone();
    }
  }
  return rstl::optional_object_null();
}

bool CAnimTreeLoopIn::VSupportsReverseView() const { return false; }

CAnimTreeEffectiveContribution CAnimTreeLoopIn::VGetContributionOfHighestInfluence() const {
  return mChild->GetContributionOfHighestInfluence();
}

rstl::string CAnimTreeLoopIn::CreatePrimitiveName(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                                  const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                                  const rstl::ncrc_ptr< CAnimTreeNode >& c) {
  return rstl::string_l("");
}

#if RSTL_RETAIL_CORRUPTION
CCharAnimTime CAnimTreeLoopIn::VGetCurrentTime() const {
  return mCurTime;
}

uint CAnimTreeLoopIn::VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return _getPOIList(time, listOut, capacity, iterator, filter,
                     mFundamentals.GetAssetSoundPointsOfInterest(),
                     mFundamentals.GetSteadyStateAnimInfo().GetDuration(), mCurTime);
}
#endif
