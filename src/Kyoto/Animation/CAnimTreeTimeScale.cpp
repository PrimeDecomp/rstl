#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimTreeTimeScale.hpp"

#include "Kyoto/Animation/CBoolPOINode.hpp"
#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"
#include "Kyoto/Animation/CAssetPOINode.hpp"
#include "Kyoto/Animation/CAssetSoundPOINode.hpp"

SAdvancementResults CAnimTreeTimeScale::VAdvanceView(const CCharAnimTime& dt) {
  if (dt.EqualsZero() && dt > CCharAnimTime::ZeroFlat()) {
    return mChild->AdvanceView(dt);
  }

  CCharAnimTime origAccelTime = mCurAccelTime;
  CCharAnimTime newTime = mCurAccelTime + dt;
  if (newTime < mTargetAccelTime) {
    CCharAnimTime integral = mTimeScale->TimeScaleIntegral(origAccelTime, newTime);
    SAdvancementResults res = mChild->AdvanceView(integral);

    if (res.mRemTime.EqualsZero()) {
      mCurAccelTime = newTime;
      return SAdvancementResults(CCharAnimTime::ZeroFlat(), res.mDeltas);

    } else {
      mCurAccelTime = mTimeScale->FindUpperLimit(origAccelTime, integral - res.mRemTime);
      CCharAnimTime elapsed = mCurAccelTime - origAccelTime;
      CCharAnimTime remaining = dt - elapsed;
      return SAdvancementResults(remaining, res.mDeltas);

    }
  } else {
    CCharAnimTime newDt = mTimeScale->TimeScaleIntegral(origAccelTime, mTargetAccelTime);
    SAdvancementResults res(CCharAnimTime(0.f), CAdvancementDeltas(
                                                    ));
    if (newDt.GreaterThanZero()) {
      res = mChild->AdvanceView(newDt);
    }
    CCharAnimTime remTime = res.mRemTime + (newTime - mTargetAccelTime);
    mCurAccelTime = mTargetAccelTime;
    return SAdvancementResults(remTime, res.mDeltas);

  }
}

CCharAnimTime CAnimTreeTimeScale::VGetTimeRemaining() const {
  CCharAnimTime timeRem = mChild->GetTimeRemaining();
  if (mTargetAccelTime == CCharAnimTime::Infinity()) {
    CCharAnimTime remaining = mTimeScale->FindUpperLimit(mCurAccelTime, timeRem) - mCurAccelTime;
    return remaining;
  }
  return GetRealLifeTime(timeRem);
}

CSteadyStateAnimInfo CAnimTreeTimeScale::VGetSteadyStateAnimInfo() const {
  CSteadyStateAnimInfo info = mChild->GetSteadyStateAnimInfo();
  CCharAnimTime originalDuration = info.GetDuration();
  if (mTargetAccelTime == CCharAnimTime::Infinity()) {
    const CCharAnimTime duration =
        mTimeScale->FindUpperLimit(CCharAnimTime::ZeroFlat(), info.GetDuration());
    return CSteadyStateAnimInfo(info.IsLooping(), duration, info.GetOffset());
  } else {
    CCharAnimTime time = mCurAccelTime.GreaterThanZero()
            ? mTimeScale->TimeScaleIntegral(CCharAnimTime::ZeroFlat(), mCurAccelTime)
            : CCharAnimTime::ZeroFlat();
    CCharAnimTime remaining = GetTimeRemaining();
    CCharAnimTime duration = mInitialTime + time + remaining;
    return CSteadyStateAnimInfo(info.IsLooping(), duration, info.GetOffset());
  }
}

rstl::ownership_transfer< IAnimReader > CAnimTreeTimeScale::VClone() const {
  return rs_new_line(139) CAnimTreeTimeScale(Cast(mChild->Clone()), mTimeScale->Clone(),
                                             mCurAccelTime, mTargetAccelTime, mInitialTime, mName);
}

rstl::ncrc_ptr< CAnimTreeNode > CAnimTreeTimeScale::VGetBestUnblendedChild() const {
  rstl::ncrc_ptr< CAnimTreeNode > child = mChild->GetBestUnblendedChild();
  if (child) {
    return rs_new_line(154)
        CAnimTreeTimeScale(Cast(child->Clone()), mTimeScale->Clone(), mCurAccelTime,
                           mTargetAccelTime, mInitialTime, mName);
  }
  return child;
}

CAnimTreeEffectiveContribution CAnimTreeTimeScale::VGetContributionOfHighestInfluence() const {
  CAnimTreeEffectiveContribution contribution = mChild->GetContributionOfHighestInfluence();
  float weight = contribution.GetContributionWeight();
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::string name = contribution.GetPrimitiveName();
#endif
  CSteadyStateAnimInfo info = GetSteadyStateAnimInfo();
  CCharAnimTime time = GetTimeRemaining();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return CAnimTreeEffectiveContribution(weight, contribution.GetPrimitive(), info, time);
#else
  return CAnimTreeEffectiveContribution(weight, name, info, time,
                                        contribution.GetAnimDatabaseIndex());
#endif
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeTimeScale::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                         uint capacity, uint iterator, TPOIFilter filter) const {
  const CCharAnimTime useTime =
      time == CCharAnimTime::Infinity() ? mChild->GetTimeRemaining() : GetRealLifeTime(time);
  const uint ret = mChild->GetBoolPOIList(useTime, listOut, capacity, iterator, filter);
  if (mTargetAccelTime > CCharAnimTime::ZeroFlat()) {
    for (uint i = 0; i < ret; ++i) {
      CCharAnimTime realTime = GetRealLifeTime(listOut[i].GetTime());
      listOut[iterator + i].SetTime(realTime);
    }
  }
  return ret;
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeTimeScale::VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut,
                                          uint capacity, uint iterator, TPOIFilter filter) const {
  const CCharAnimTime useTime =
      time == CCharAnimTime::Infinity() ? mChild->GetTimeRemaining() : GetRealLifeTime(time);
  const uint ret = mChild->GetInt32POIList(useTime, listOut, capacity, iterator, filter);
  if (mTargetAccelTime > CCharAnimTime::ZeroFlat()) {
    for (uint i = 0; i < ret; ++i) {
      CCharAnimTime realTime = GetRealLifeTime(listOut[i].GetTime());
      listOut[i + iterator].SetTime(realTime);
    }
  }
  return ret;
}
#endif

uint CAnimTreeTimeScale::VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                             uint capacity, uint iterator,
                                             TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mChild->VGetParticlePOIList(GetRealLifeTime(time), listOut, capacity, iterator, filter);
#else
  const CCharAnimTime useTime =
      time == CCharAnimTime::Infinity() ? mChild->GetTimeRemaining() : GetRealLifeTime(time);
  const uint ret = mChild->GetParticlePOIList(useTime, listOut, capacity, iterator, filter);
  if (mTargetAccelTime > CCharAnimTime::ZeroFlat()) {
    for (uint i = 0; i < ret; ++i) {
      CCharAnimTime realTime = GetRealLifeTime(listOut[i].GetTime());
      listOut[i + iterator].SetTime(realTime);
    }
  }
  return ret;
#endif
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeTimeScale::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                          uint capacity, uint iterator, TPOIFilter filter) const {
  const CCharAnimTime useTime =
      time == CCharAnimTime::Infinity() ? mChild->GetTimeRemaining() : GetRealLifeTime(time);
  const uint ret = mChild->GetSoundPOIList(useTime, listOut, capacity, iterator, filter);
  if (mTargetAccelTime > CCharAnimTime::ZeroFlat()) {
    for (uint i = 0; i < ret; ++i) {
      CCharAnimTime realTime = GetRealLifeTime(listOut[i].GetTime());
      listOut[i + iterator].SetTime(realTime);
    }
  }
  return ret;
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeTimeScale::VGetAssetSoundPOIList(const CCharAnimTime& time,
                                               CAssetSoundPOINode* listOut, uint capacity,
                                               uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mChild->VGetAssetSoundPOIList(GetRealLifeTime(time), listOut, capacity, iterator, filter);
#else
  const CCharAnimTime useTime =
      time == CCharAnimTime::Infinity() ? mChild->GetTimeRemaining() : GetRealLifeTime(time);
  const uint ret = mChild->GetAssetSoundPOIList(useTime, listOut, capacity, iterator, filter);
  if (mTargetAccelTime > CCharAnimTime::ZeroFlat()) {
    for (uint i = 0; i < ret; ++i) {
      CCharAnimTime realTime = GetRealLifeTime(listOut[i].GetTime());
      listOut[i + iterator].SetTime(realTime);
    }
  }
  return ret;
#endif
}

uint CAnimTreeTimeScale::VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut,
                                          uint capacity, uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mChild->VGetAssetPOIList(GetRealLifeTime(time), listOut, capacity, iterator, filter);
#else
  const CCharAnimTime useTime =
      time == CCharAnimTime::Infinity() ? mChild->GetTimeRemaining() : GetRealLifeTime(time);
  const uint ret = mChild->GetAssetPOIList(useTime, listOut, capacity, iterator, filter);
  if (mTargetAccelTime > CCharAnimTime::ZeroFlat()) {
    for (uint i = 0; i < ret; ++i) {
      CCharAnimTime realTime = GetRealLifeTime(listOut[i].GetTime());
      listOut[i + iterator].SetTime(realTime);
    }
  }
  return ret;
#endif
}
#endif

#if !RSTL_RETAIL_CORRUPTION
bool CAnimTreeTimeScale::VGetBoolPOIState(TPOIName name) const {
  return mChild->VGetBoolPOIState(name);
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
s32 CAnimTreeTimeScale::VGetInt32POIState(TPOIName name) const {
  return mChild->VGetInt32POIState(name);
}
#endif

CParticleData::EParentedMode CAnimTreeTimeScale::VGetParticlePOIState(TPOIName name) const {
  return mChild->VGetParticlePOIState(name);
}

rstl::optional_object< rstl::ownership_transfer< IAnimReader > > CAnimTreeTimeScale::VSimplified() {
  rstl::optional_object< rstl::ownership_transfer< IAnimReader > > simp = mChild->Simplified();
  if (simp) {
    return rstl::ownership_transfer< IAnimReader >(rs_new_line(393) CAnimTreeTimeScale(
        Cast(*simp), mTimeScale->Clone(), mCurAccelTime, mTargetAccelTime, mInitialTime, mName));
  }
  if (mCurAccelTime == mTargetAccelTime) {
    return mChild->Clone();
  }
  return rstl::optional_object_null();
}

void CAnimTreeTimeScale::VSetPhase(float phase) {
  mChild->VSetPhase(phase);
}

CCharAnimTime CAnimTreeTimeScale::GetRealLifeTime(const CCharAnimTime& time) const {
  CCharAnimTime timeRem = mChild->GetTimeRemaining();
  CCharAnimTime ret(rstl::min_val(time.GetSeconds(), timeRem.GetSeconds()));
#if RSTL_RETAIL_CORRUPTION
  if (mTargetAccelTime == CCharAnimTime::Infinity()) {
    return mTimeScale->TimeScaleIntegral(mCurAccelTime, mCurAccelTime + ret);
  }
#endif
  if (mTargetAccelTime > CCharAnimTime::ZeroFlat()) {
    CCharAnimTime accelRemaining = mTargetAccelTime - mCurAccelTime;
    if (ret < accelRemaining) {
      return mTimeScale->TimeScaleIntegral(mCurAccelTime, mCurAccelTime + ret);
    } else {
      CCharAnimTime integral = mTimeScale->TimeScaleIntegral(mCurAccelTime, mTargetAccelTime);
#if RSTL_RETAIL_CORRUPTION
      return integral + (ret - accelRemaining);
#else
      if (integral > ret) {
        CCharAnimTime upper = mTimeScale->FindUpperLimit(mCurAccelTime, ret);
        return upper - mCurAccelTime;
      } else {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
        return accelRemaining + (ret - integral);
#else
        return integral + (ret - integral);
#endif
      }
#endif
    }
  }
  return ret;
}

rstl::string CAnimTreeTimeScale::CreatePrimitiveName(const rstl::ncrc_ptr< CAnimTreeNode >& node,
                                                     float scaleA, const CCharAnimTime& time,
                                                     float scaleB) {
#if RSTL_PRIME1
  return rstl::string("");
#else
  return rstl::string_l("");
#endif
}

#if RSTL_RETAIL_CORRUPTION
CAnimTreeNode::TPrunedTransition CAnimTreeTimeScale::VPruneTransition(CAnimTreeNode*) {
  return mChild->VPruneTransition(this);
}

CCharAnimTime CAnimTreeTimeScale::VGetCurrentTime() const {
  return mChild->GetCurrentTime();
}

float CAnimTreeTimeScale::VGetPhase() const {
  return mChild->VGetPhase();
}
#endif
