#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimTreeLoopIn.hpp"

#include "Kyoto/Animation/CSegIdMaskMap.hpp"
#include "Kyoto/Animation/CSequenceHelper.hpp"
#include "Kyoto/Animation/CTreeUtils.hpp"
#include "Kyoto/Math/CloseEnough.hpp"

template < class T >
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint _getPOIList(const CCharAnimTime& time, T* listOut, uint capacity, uint iterator,
                 const CSegIdMaskMap& mask, const rstl::vector< T >& stream,
                 const CCharAnimTime& curTime) {
  uint ret = 0;
  CCharAnimTime curTimeCopy(curTime);
  uint count = stream.size();
  CCharAnimTime tmpTime = curTime + time;
  uint it = iterator;
  while (it < count) {
    T node(stream[it]);
    if (node.GetTime() > tmpTime)
      break;
    if ((node.GetUnk2C() & mask.GetMask(node.GetSegId())) && node.GetTime() >= curTimeCopy) {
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
#else
uint _getPOIList(const CCharAnimTime& time, T* listOut, uint capacity, uint iterator, int additive,
                 const rstl::vector< T >& stream, const CCharAnimTime& curTime) {
  uint ret = 0;
  CCharAnimTime curTimeCopy(curTime);
  uint count = stream.size();
  CCharAnimTime tmpTime = curTime + time;
  uint it = iterator;
  while (it < count) {
    T node(stream[it]);
    if (node.GetTime() > tmpTime)
      break;
    if (node.GetTime() >= curTimeCopy) {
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
#endif

CAnimTreeLoopIn::CAnimTreeLoopIn(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                 const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                 const rstl::ncrc_ptr< CAnimTreeNode >& c,
                                 const CAnimSysContext& animCtx, const rstl::string& name)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
: CAnimTreeSingleChild(CTreeUtils::GetTransitionTree(a, c, animCtx, false), name)
#else
: CAnimTreeSingleChild(CTreeUtils::GetTransitionTree(a, c, animCtx), name)
#endif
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
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
        CTreeUtils::GetTransitionTree(origChild, mNextAnim, mAnimCtx, false);
#else
        CTreeUtils::GetTransitionTree(origChild, mNextAnim, mAnimCtx);
#endif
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

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeLoopIn::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                      uint capacity, uint iterator,
                                      const CSegIdMaskMap& mask) const {
  return _getPOIList(time, listOut, capacity, iterator, mask,
                     mFundamentals.GetBoolPointsOfInterest(), mCurTime);
}
#else
uint CAnimTreeLoopIn::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                      uint capacity, uint iterator, int additive) const {
  return _getPOIList(time, listOut, capacity, iterator, additive,
                     mFundamentals.GetBoolPointsOfInterest(), mCurTime);
}

uint CAnimTreeLoopIn::VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut,
                                       uint capacity, uint iterator, int additive) const {
  return _getPOIList(time, listOut, capacity, iterator, additive,
                     mFundamentals.GetInt32PointsOfInterest(), mCurTime);
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeLoopIn::VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                          uint capacity, uint iterator,
                                          const CSegIdMaskMap& mask) const {
  return _getPOIList(time, listOut, capacity, iterator, mask,
                     mFundamentals.GetParticlePointsOfInterest(), mCurTime);
}
#else
uint CAnimTreeLoopIn::VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                          uint capacity, uint iterator, int additive) const {
  return _getPOIList(time, listOut, capacity, iterator, additive,
                     mFundamentals.GetParticlePointsOfInterest(), mCurTime);
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeLoopIn::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                       uint capacity, uint iterator,
                                       const CSegIdMaskMap& mask) const {
  return _getPOIList(time, listOut, capacity, iterator, mask,
                     mFundamentals.GetSoundPointsOfInterest(), mCurTime);
}

const CVisibilityAnimationDataReader* CAnimTreeLoopIn::VGetVisibilityDataAtCurrentTime() const {
  return mChild->GetVisibilityDataAtCurrentTime();
}

const CVisibilityAnimationDataReader*
CAnimTreeLoopIn::VGetVisibilityDataAtTime(const CCharAnimTime& time) const {
  return mChild->GetVisibilityDataAtTime(time);
}
#else
uint CAnimTreeLoopIn::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                       uint capacity, uint iterator, int additive) const {
  return _getPOIList(time, listOut, capacity, iterator, additive,
                     mFundamentals.GetSoundPointsOfInterest(), mCurTime);
}
#endif

rstl::ownership_transfer< IAnimReader > CAnimTreeLoopIn::VClone() const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return rs_new_line(255) CAnimTreeLoopIn(Cast(mChild->Clone()), Cast(mNextAnim->Clone()),
                                          mDidLoopIn, mAnimCtx, mName, mFundamentals, mCurTime);
#else
  return rs_new CAnimTreeLoopIn(Cast(mChild->Clone()), mNextAnim, mDidLoopIn, mAnimCtx, mName,
                                mFundamentals, mCurTime);
#endif
}

rstl::rc_ptr< CAnimTreeNode > CAnimTreeLoopIn::VGetBestUnblendedChild() const {
  rstl::rc_ptr< CAnimTreeNode > child = mChild->GetBestUnblendedChild();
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
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  } else if (mDidLoopIn && mChild->GetTimeRemaining().EqualsZero()) {
    return mChild->Clone();
  }
#else
  } else if (mDidLoopIn) {
    if (mChild->GetTimeRemaining().EqualsZero()) {
      return mChild->Clone();
    }
  }
#endif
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

