#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimTreeTransition.hpp"

#include "Kyoto/Animation/CCharAnimMemoryMetrics.hpp"

#include "Kyoto/Math/CloseEnough.hpp"

#if !RSTL_PRIME1 && !RSTL_RETAIL_CORRUPTION
uint CAnimTreeTransition::GetLoopPOIHash() {
  static uint hash = CPOINode::GetHashForString("Loop");
  return hash;
}
#endif

CAnimTreeTransition::CAnimTreeTransition(const bool characterSpaceBlend,
                                         const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                         const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                         const CCharAnimTime& duration,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                                         int blendCurve,
#endif
                                         RSTL_PRIME1_CONST bool runA,
#if RSTL_RETAIL_CORRUPTION
                                         const bool loopA,
#endif
                                         RSTL_PRIME1_CONST int flags,
                                         const rstl::string& name)
: CAnimTreeTweenBase(characterSpaceBlend, a, b, flags, name)
, mTransDur(duration)
, mTimeInTrans(0.f)
#if RSTL_RETAIL_CORRUPTION
, mStartDelay(0.f)
#endif
, mRunA(runA)
#if RSTL_RETAIL_CORRUPTION
, mLoopA(loopA)
#elif RSTL_PRIME1
, mLoopA(a->GetBoolPOIState("Loop"))
#else
, mLoopA(a->GetBoolPOIState(GetLoopPOIHash()))
#endif
, mInitialized(false)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mBlendCurve(blendCurve)
#endif
{
#if RSTL_RETAIL_CORRUPTION
  const CCharAnimTime remaining = b->GetTimeRemaining();
  if (remaining < mTransDur) {
    mStartDelay = mTransDur - remaining;
  }
#endif
  AddNodeSize(19);
}

CAnimTreeTransition::CAnimTreeTransition(
    const bool characterSpaceBlend, const rstl::ncrc_ptr< CAnimTreeNode >& a,
    const rstl::ncrc_ptr< CAnimTreeNode >& b, const CCharAnimTime& duration,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    int blendCurve,
#endif
    const CCharAnimTime& timeInTrans, const bool runA, RSTL_KYOTO_SCALAR_PARAM_CONST bool loopA,
    RSTL_PRIME1_CONST int flags, const rstl::string& name, RSTL_PRIME1_CONST bool initialized)
: CAnimTreeTweenBase(characterSpaceBlend, a, b, flags, name)
, mTransDur(duration)
, mTimeInTrans(timeInTrans)
#if RSTL_RETAIL_CORRUPTION
, mStartDelay(0.f)
#endif
, mRunA(runA)
, mLoopA(loopA)
, mInitialized(initialized)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mBlendCurve(blendCurve)
#endif
{
#if RSTL_RETAIL_CORRUPTION
  const CCharAnimTime remaining = b->GetTimeRemaining();
  if (remaining < mTransDur) {
    mStartDelay = mTransDur - remaining;
  }
#endif
  AddNodeSize(19);
}

CAnimTreeTransition::~CAnimTreeTransition() {
#if RSTL_PRIME1
  CCharAnimMemoryMetrics::SubtractFromTotalSize(19, CCharAnimMemoryMetrics::kASS_Two);
#endif
}

rstl::optional_object< rstl::ownership_transfer< IAnimReader > >
CAnimTreeTransition::VSimplified() {
  if (close_enough(GetBlendingWeight(), 1.f)) {
    rstl::optional_object< rstl::ownership_transfer< IAnimReader > > simp = mB->Simplified();
    if (simp)
      return simp;
    return mB->Clone();
  }
  return CAnimTreeTweenBase::VSimplified();
}

rstl::optional_object< rstl::ownership_transfer< IAnimReader > >
CAnimTreeTransition::VReverseSimplified() {
  if (close_enough(GetBlendingWeight(), 0.f))
    return mA->Clone();
  return CAnimTreeTweenBase::VReverseSimplified();
}

rstl::pair< CCharAnimTime, CAdvancementDeltas >
CAnimTreeTransition::AdvanceViewForTransitionalPeriod(const CCharAnimTime& time) {
  IncAdvancementDepth();
  CDoubleChildAdvancementResult res = AdvanceViewBothChildren(time, mRunA, mLoopA);
  DecAdvancementDepth();
  const CCharAnimTime& trueAdvancement = res.GetTrueAdvancement();
  if (trueAdvancement.EqualsZero())
    return rstl::pair< CCharAnimTime, CAdvancementDeltas >(
        CCharAnimTime::ZeroFlat(),
        CAdvancementDeltas(CVector3f::Zero(), CQuaternion::NoRotation()));

  float oldWeight = GetBlendingWeight();
  mTimeInTrans += trueAdvancement;
  float newWeight = GetBlendingWeight();
  if (ShouldCullTree()) {
    if (newWeight < 0.5f)
      mCullSelector = 1;
    else
      mCullSelector = 2;
  }
  const CAdvancementDeltas& leftDeltas = res.GetLeftAdvancementDeltas();
  const CAdvancementDeltas& rightDeltas = res.GetRightAdvancementDeltas();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  switch (GetBlendRoot() & (kBlendRoot_Offset | kBlendRoot_Rotation)) {
  case kBlendRoot_Offset:
    return rstl::pair< CCharAnimTime, CAdvancementDeltas >(
        trueAdvancement, CAdvancementDeltas::InterpolateTranslationOnly(leftDeltas, rightDeltas,
                                                                        oldWeight, newWeight));
  case kBlendRoot_Rotation:
    return rstl::pair< CCharAnimTime, CAdvancementDeltas >(
        trueAdvancement,
        CAdvancementDeltas::InterpolateRotationOnly(leftDeltas, rightDeltas, oldWeight, newWeight));
  case kBlendRoot_Offset | kBlendRoot_Rotation:
#else
  if (GetBlendRoot() & kBlendRoot_Offset) {
#endif
    return rstl::pair< CCharAnimTime, CAdvancementDeltas >(
        trueAdvancement,
        CAdvancementDeltas::Interpolate(leftDeltas, rightDeltas, oldWeight, newWeight));
  }
  return rstl::pair< CCharAnimTime, CAdvancementDeltas >(trueAdvancement, rightDeltas);
}
SAdvancementResults CAnimTreeTransition::VAdvanceView(const CCharAnimTime& time) {

  if (time.EqualsZero()) {
    IncAdvancementDepth();
    mB->AdvanceView(time);
    if (mRunA)
      mA->AdvanceView(time);
    DecAdvancementDepth();
    if (ShouldCullTree())
      mCullSelector = 1;
    return SAdvancementResults(CCharAnimTime::ZeroFlat(),
                               CAdvancementDeltas(CVector3f::Zero(), CQuaternion::NoRotation()));

  }
  if (!mInitialized)
    mInitialized = true;
  if (mTimeInTrans + time < mTransDur) {
    rstl::pair< CCharAnimTime, CAdvancementDeltas > res = AdvanceViewForTransitionalPeriod(time);
    return SAdvancementResults(time - res.first, res.second);

  }
  CCharAnimTime transTimeRem = mTransDur - mTimeInTrans;
  rstl::pair< CCharAnimTime, CAdvancementDeltas > res(
      CCharAnimTime(0.f), CAdvancementDeltas(CVector3f::Zero(), CQuaternion::NoRotation()));

  if (transTimeRem.GreaterThanZero()) {
    res = AdvanceViewForTransitionalPeriod(transTimeRem);
    if (res.first != transTimeRem)
      return SAdvancementResults(res.first, res.second);

  }
  CCharAnimTime remainder = time - transTimeRem;
  return SAdvancementResults(remainder, res.second);

}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS

SAdvancementResults
CAnimTreeTransition::VGetAdvancementResults(const CCharAnimTime& time,
                                            const CCharAnimTime& startOffset) const {
  if (GetBlendRoot() && startOffset + time < mTransDur) {
    SAdvancementResults a =
        mLoopA
            ? mA->VGetAdvancementResults(time, startOffset)
            : SAdvancementResults(CCharAnimTime::ZeroFlat(),
                                  CAdvancementDeltas(CVector3f::Zero(), CQuaternion::NoRotation()));
    SAdvancementResults b = mB->VGetAdvancementResults(time, startOffset);
    float inverseDuration = 1.f / mTransDur.GetSeconds();
    float startWeight = inverseDuration * startOffset.GetSeconds();
    float endWeight = inverseDuration * (startOffset + time).GetSeconds();
    switch (GetBlendRoot() & (kBlendRoot_Offset | kBlendRoot_Rotation)) {
    case kBlendRoot_Offset:
      return SAdvancementResults(b.mRemTime, CAdvancementDeltas::InterpolateTranslationOnly(
                                                 a.mDeltas, b.mDeltas, startWeight, endWeight));
    case kBlendRoot_Rotation:
      return SAdvancementResults(b.mRemTime, CAdvancementDeltas::InterpolateRotationOnly(
                                                 a.mDeltas, b.mDeltas, startWeight, endWeight));
    case kBlendRoot_Offset | kBlendRoot_Rotation:
      return SAdvancementResults(b.mRemTime, CAdvancementDeltas::Interpolate(
                                                 a.mDeltas, b.mDeltas, startWeight, endWeight));
    }
  }
  return mB->VGetAdvancementResults(time, startOffset);
}
#endif

rstl::ownership_transfer< IAnimReader > CAnimTreeTransition::VClone() const {
  return rs_new_line(339)
      CAnimTreeTransition(CharacterSpaceBlend(), Cast(mA->Clone()), Cast(mB->Clone()), mTransDur,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                          mBlendCurve,
#endif
                          mTimeInTrans, mRunA, mLoopA, GetBlendRoot(), mName, mInitialized);
}

float CAnimTreeTransition::VGetBlendingWeight() const {
  if (mTransDur.GreaterThanZero()) {
    float t = 1.f / mTransDur.GetSeconds() * mTimeInTrans.GetSeconds();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    if (mBlendCurve == 1)
      return 0.5f - 0.5f * CMath::FastCosR(3.1415927f * t);
#endif
    return t;
  }
  return 1.f;
}

CCharAnimTime CAnimTreeTransition::VGetTimeRemaining() const {
#if RSTL_RETAIL_CORRUPTION
  return mB->VGetTimeRemaining() + mStartDelay;
#else
  return rstl::max_val< TMaxAnimTime >(mB->VGetTimeRemaining(), mTransDur - mTimeInTrans);
#endif
}

CSteadyStateAnimInfo CAnimTreeTransition::VGetSteadyStateAnimInfo() const {
  CSteadyStateAnimInfo info = mB->GetSteadyStateAnimInfo();
  return CSteadyStateAnimInfo(info.IsLooping(),
                              rstl::max_val< TMaxAnimTime >(mTransDur, info.GetDuration()),
                              info.GetOffset());
}

rstl::string CAnimTreeTransition::CreatePrimitiveName(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                                      const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                                      float duration) {
  return rstl::string_l("");
}

void CAnimTreeTransition::SetBlendingWeight(float weight) {
  rstl::rc_ptr< CAnimTreeNode > right = GetRightChild();
  static_cast< CAnimTreeTweenBase* >(right.GetPtr())->SetBlendingWeight(weight);
}

rstl::ncrc_ptr< CAnimTreeNode > CAnimTreeTransition::VGetBestUnblendedChild() const {
  rstl::rc_ptr< CAnimTreeNode > right = GetRightChild();
  rstl::ncrc_ptr< CAnimTreeNode > best = right->GetBestUnblendedChild();
  if (!best) {
    return right;
  }
  return best;
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeTransition::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                          uint capacity, uint iterator, TPOIFilter filter) const {
  if (mRunA || mLoopA) {
    return CAnimTreeDoubleChild::VGetBoolPOIList(time, listOut, capacity, iterator, filter);
  }
  return mB->GetBoolPOIList(time, listOut, capacity, iterator, filter);
}
#endif

uint CAnimTreeTransition::VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                              uint capacity, uint iterator,
                                              TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  if (mRunA || mLoopA) {
    return CAnimTreeDoubleChild::VGetParticlePOIList(time, listOut, capacity, iterator, filter);
  }
  return mB->VGetParticlePOIList(time, listOut, capacity, iterator, filter);
#else
  if (mRunA || mLoopA) {
    return CAnimTreeDoubleChild::VGetParticlePOIList(time, listOut, capacity, iterator, filter);
  }
  return mB->GetParticlePOIList(time, listOut, capacity, iterator, filter);
#endif
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeTransition::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                           uint capacity, uint iterator, TPOIFilter filter) const {
  if (mRunA || mLoopA) {
    return CAnimTreeDoubleChild::VGetSoundPOIList(time, listOut, capacity, iterator, filter);
  }
  return mB->GetSoundPOIList(time, listOut, capacity, iterator, filter);
}
#endif

uint CAnimTreeTransition::VGetAssetSoundPOIList(const CCharAnimTime& time,
                                                CAssetSoundPOINode* listOut, uint capacity,
                                                uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mB->VGetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
#else
  if (mRunA || mLoopA) {
    return CAnimTreeDoubleChild::VGetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
  }
  return mB->GetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
#endif
}

uint CAnimTreeTransition::VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut,
                                           uint capacity, uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  if (mRunA || mLoopA) {
    return CAnimTreeDoubleChild::VGetAssetPOIList(time, listOut, capacity, iterator, filter);
  }
  return mB->VGetAssetPOIList(time, listOut, capacity, iterator, filter);
#else
  if (mRunA || mLoopA) {
    return CAnimTreeDoubleChild::VGetAssetPOIList(time, listOut, capacity, iterator, filter);
  }
  return mB->GetAssetPOIList(time, listOut, capacity, iterator, filter);
#endif
}
#else

#if !RSTL_KYOTO_BLEND_ROOT_FLAGS_IN_TWEEN_BASE
const int CAnimTreeTweenBase::kBlendRoot_Offset = 1;
const int CAnimTreeTweenBase::kBlendRoot_Rotation = 2;
#endif
#endif

#if RSTL_RETAIL_CORRUPTION
CCharAnimTime CAnimTreeTransition::VGetCurrentTime() const {
  return mB->GetCurrentTime();
}
#endif
