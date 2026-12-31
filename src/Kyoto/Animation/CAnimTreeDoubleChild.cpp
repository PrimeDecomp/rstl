#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimTreeDoubleChild.hpp"
#include "Kyoto/Animation/CAnimTreeNode.hpp"

#include "Kyoto/Animation/CBoolPOINode.hpp"
#include "Kyoto/Animation/CCharAnimMemoryMetrics.hpp"

#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Animation/CPOINode.hpp"

#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"
#include "Kyoto/Animation/IAnimReader.hpp"

#include "Kyoto/Math/CloseEnough.hpp"
#include "stdlib.h"
#include "Kyoto/Animation/CAssetPOINode.hpp"
#include "Kyoto/Animation/CAssetSoundPOINode.hpp"

CAnimTreeDoubleChild::CAnimTreeDoubleChild(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                           const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                           const rstl::string& name)
: CAnimTreeNode(name)
, mA(a)
, mB(b) {
  AddNodeSize(8);
}

SAdvancementResults CAnimTreeDoubleChild::VAdvanceView(const CCharAnimTime& time) {
  SAdvancementResults resA = mA->VAdvanceView(time);
  SAdvancementResults resB = mB->VAdvanceView(time);
  return resA.GetRemainder() > resB.GetRemainder() ? resA : resB;
}

CAnimTreeDoubleChild::~CAnimTreeDoubleChild() {
#if RSTL_PRIME1
  CCharAnimMemoryMetrics::SubtractFromTotalSize(8, CCharAnimMemoryMetrics::kASS_Two);
#endif
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeDoubleChild::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                           uint capacity, uint iterator, TPOIFilter filter) const {
  uint count = mA->GetBoolPOIList(time, listOut, capacity, iterator, filter);
  count += mB->GetBoolPOIList(time, listOut, capacity, count + iterator, filter);
  if (count > capacity) {
    count = capacity;
  }
  qsort(listOut, count, sizeof(CBoolPOINode), CPOINode::compare);
  return count;
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeDoubleChild::VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
  uint count = mA->GetInt32POIList(time, listOut, capacity, iterator, filter);
  count += mB->GetInt32POIList(time, listOut, capacity, count + iterator, filter);
  if (count > capacity) {
    count = capacity;
  }
  qsort(listOut, count, sizeof(CInt32POINode), CPOINode::compare);
  return count;
}
#endif

uint CAnimTreeDoubleChild::VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                               uint capacity, uint iterator,
                                               TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  uint count = mA->VGetParticlePOIList(time, listOut, capacity, iterator, filter);
  count += mB->VGetParticlePOIList(time, listOut, capacity, count + iterator, filter);
#else
  uint count = mA->GetParticlePOIList(time, listOut, capacity, iterator, filter);
  count += mB->GetParticlePOIList(time, listOut, capacity, count + iterator, filter);
#endif
  if (count > capacity) {
    count = capacity;
  }
  qsort(listOut, count, sizeof(CParticlePOINode), CPOINode::compare);
  return count;
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeDoubleChild::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
  uint count = mA->GetSoundPOIList(time, listOut, capacity, iterator, filter);
  count += mB->GetSoundPOIList(time, listOut, capacity, count + iterator, filter);
  if (count > capacity) {
    count = capacity;
  }
  qsort(listOut, count, sizeof(CSoundPOINode), CPOINode::compare);
  return count;
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeDoubleChild::VGetAssetSoundPOIList(const CCharAnimTime& time,
                                                 CAssetSoundPOINode* listOut, uint capacity,
                                                 uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  uint count = mA->VGetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
  count += mB->VGetAssetSoundPOIList(time, listOut, capacity, count + iterator, filter);
#else
  uint count = mA->GetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
  count += mB->GetAssetSoundPOIList(time, listOut, capacity, count + iterator, filter);
#endif
  if (count > capacity) {
    count = capacity;
  }
  qsort(listOut, count, sizeof(CAssetSoundPOINode), CPOINode::compare);
  return count;
}

uint CAnimTreeDoubleChild::VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  uint count = mA->VGetAssetPOIList(time, listOut, capacity, iterator, filter);
  count += mB->VGetAssetPOIList(time, listOut, capacity, count + iterator, filter);
#else
  uint count = mA->GetAssetPOIList(time, listOut, capacity, iterator, filter);
  count += mB->GetAssetPOIList(time, listOut, capacity, count + iterator, filter);
#endif
  if (count > capacity) {
    count = capacity;
  }
  qsort(listOut, count, sizeof(CAssetPOINode), CPOINode::compare);
  return count;
}
#endif

#if !RSTL_RETAIL_CORRUPTION
bool CAnimTreeDoubleChild::VGetBoolPOIState(TPOIName name) const {
  return mB->VGetBoolPOIState(name);
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
s32 CAnimTreeDoubleChild::VGetInt32POIState(TPOIName name) const {
  return mB->VGetInt32POIState(name);
}
#endif

CParticleData::EParentedMode CAnimTreeDoubleChild::VGetParticlePOIState(TPOIName name) const {
  return mB->VGetParticlePOIState(name);
}

CAnimTreeEffectiveContribution CAnimTreeDoubleChild::VGetContributionOfHighestInfluence() const {
  CAnimTreeEffectiveContribution a = mA->GetContributionOfHighestInfluence();
  CAnimTreeEffectiveContribution b = mB->GetContributionOfHighestInfluence();
#if RSTL_RETAIL_CORRUPTION
  const float weight = GetRightChildWeight();
  const float inverseWeight = 1.f - weight;
  const float leftWeight = inverseWeight * a.GetContributionWeight();
  const float rightWeight = weight * b.GetContributionWeight();
#else
  RSTL_ECHOES_CONST float leftWeight = a.GetContributionWeight() * GetLeftChildWeight();
  RSTL_ECHOES_CONST float rightWeight = b.GetContributionWeight() * GetRightChildWeight();
#endif
  return leftWeight > rightWeight
             ? CAnimTreeEffectiveContribution(leftWeight, a.GetPrimitive(),
                                              a.GetSteadyStateAnimInfo(), a.GetTimeRemaining()
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
                                                                              ,
                                              a.GetAnimDatabaseIndex()
#endif
                                                  )
             : CAnimTreeEffectiveContribution(rightWeight, b.GetPrimitive(),
                                              b.GetSteadyStateAnimInfo(), b.GetTimeRemaining()
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
                                                                              ,
                                              b.GetAnimDatabaseIndex()
#endif
               );
}

uint CAnimTreeDoubleChild::VGetNumChildren() const {
  const uint rightCount = mB->VGetNumChildren();
  return mA->VGetNumChildren() + 2 + rightCount;
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS

uint CAnimTreeDoubleChild::VGetNumDirectChildren() const { return 2; }

CAnimTreeNode::TDirectChild CAnimTreeDoubleChild::VGetDirectChild(uint index) const {
  if (index < 2) {
    return index == 0 ? GetLeftChild() : GetRightChild();
  }
  return TDirectChild(nullptr);
}
#endif

#if RSTL_RETAIL_CORRUPTION
inline
#endif
CAnimTreeDoubleChild::CDoubleChildAdvancementResult::CDoubleChildAdvancementResult(
    const CCharAnimTime& time, const CAdvancementDeltas& left, const CAdvancementDeltas& right)
: mTrueAdvancement(time)
, mLeftDeltas(left)
, mRightDeltas(right) {}

CAnimTreeDoubleChild::CDoubleChildAdvancementResult
CAnimTreeDoubleChild::AdvanceViewBothChildren(const CCharAnimTime& time, bool runLeft,
                                              bool loopLeft) {
#if RSTL_RETAIL_CORRUPTION
  CCharAnimTime trueAdvancement = time;
#endif
  CCharAnimTime leftRemaining = time;
  CCharAnimTime totalTime = !runLeft   ? CCharAnimTime::ZeroFlat()
                            : loopLeft ? CCharAnimTime::Infinity()
                                       : mA->VGetTimeRemaining();
  CVector3f leftOffset(0.f, 0.f, 0.f);
  CQuaternion leftRotation = CQuaternion::NoRotation();
  CCharAnimTime rightRemaining = time;
  CVector3f rightOffset(0.f, 0.f, 0.f);
  CQuaternion rightRotation = CQuaternion::NoRotation();
  if (time.GreaterThanZero()) {
#if RSTL_RETAIL_CORRUPTION
    if (leftRemaining.GreaterThanZero() &&
#else
    while (leftRemaining.GreaterThanZero() &&
#endif
           !close_enough(leftRemaining.GetSeconds(), 0.f) && totalTime.GreaterThanZero() &&
           (loopLeft || !close_enough(totalTime.GetSeconds(), 0.f))) {
      SAdvancementResults result = mA->AdvanceView(leftRemaining);

      rstl::optional_object< rstl::ownership_transfer< IAnimReader > > simplified =
          mA->Simplified();
      if (simplified.valid())
        mA = Cast(*simplified);
      CAdvancementDeltas deltas = result.GetAdvancementDeltas();
      CVector3f offset = deltas.GetOffsetDelta();
      CQuaternion rotation = deltas.GetOrientationDelta();
      leftOffset += offset;
      leftRotation *= rotation;
      if (!loopLeft)
        totalTime = mA->VGetTimeRemaining();
      leftRemaining = result.GetRemainder();
    }
#if RSTL_RETAIL_CORRUPTION
    if (rightRemaining.GreaterThanZero() &&
#else
    while (rightRemaining.GreaterThanZero() &&
#endif
           !close_enough(rightRemaining.GetSeconds(), 0.f)) {
      SAdvancementResults result = mB->AdvanceView(rightRemaining);

      rstl::optional_object< rstl::ownership_transfer< IAnimReader > > simplified =
          mB->Simplified();
      if (simplified.valid())
        mB = Cast(*simplified);
      CAdvancementDeltas deltas = result.GetAdvancementDeltas();
      CVector3f offset = deltas.GetOffsetDelta();
      CQuaternion rotation = deltas.GetOrientationDelta();
      rightOffset += offset;
      rightRotation *= rotation;
      rightRemaining = result.GetRemainder();
#if RSTL_RETAIL_CORRUPTION
      trueAdvancement = CCharAnimTime(
          rstl::max_val(0.f, trueAdvancement.GetSeconds() - rightRemaining.GetSeconds()));
#endif
    }
  }
  return CDoubleChildAdvancementResult(
#if RSTL_RETAIL_CORRUPTION
      trueAdvancement,
#else
      time,
#endif
      CAdvancementDeltas(leftOffset, leftRotation), CAdvancementDeltas(rightOffset, rightRotation));
}

#if RSTL_RETAIL_CORRUPTION
float CAnimTreeDoubleChild::VGetPhase() const {
  const CAnimTreeEffectiveContribution a = mA->GetContributionOfHighestInfluence();
  const CAnimTreeEffectiveContribution b = mB->GetContributionOfHighestInfluence();
  const float weight = GetRightChildWeight();
  const float inverseWeight = 1.f - weight;
  const float leftWeight = inverseWeight * a.GetContributionWeight();
  const float rightWeight = weight * b.GetContributionWeight();
  return leftWeight > rightWeight ? mA->VGetPhase() : mB->VGetPhase();
}
#endif

void CAnimTreeDoubleChild::VSetPhase(float phase) {
  mA->VSetPhase(phase);
  mB->VSetPhase(phase);
}

SAdvancementResults
CAnimTreeDoubleChild::VGetAdvancementResults(const CCharAnimTime& time,
                                             const CCharAnimTime& startOffset) const {
  SAdvancementResults resA = mA->VGetAdvancementResults(time, startOffset);
  SAdvancementResults resB = mB->VGetAdvancementResults(time, startOffset);
  return resA.GetRemainder() > resB.GetRemainder() ? resA : resB;
}

#if RSTL_RETAIL_CORRUPTION
SAdvancementResults CAnimTreeDoubleChild::VGetRootAdvancementResults(
    const CCharAnimTime& time, const CCharAnimTime& startOffset) const {
  SAdvancementResults resA = mA->VGetRootAdvancementResults(time, startOffset);
  SAdvancementResults resB = mB->VGetRootAdvancementResults(time, startOffset);
  return resA.GetRemainder() > resB.GetRemainder() ? resA : resB;
}
#endif

rstl::ncrc_ptr< CAnimTreeNode > CAnimTreeDoubleChild::VGetBestUnblendedChild() const {
  TDirectChild child = GetRightChildWeight() > 0.5f ? mB : mA;
  if (!child) {
    return child;
  }

  rstl::ncrc_ptr< CAnimTreeNode > best = child->GetBestUnblendedChild();
  if (!best) {
    return child;
  }

  return best;
}

void CAnimTreeDoubleChild::VGetWeightedReaders(
    float weight, rstl::reserved_vector< rstl::pair< float, IAnimReader* >, 16 >& out) const {
  mA->VGetWeightedReaders(weight, out);
  mB->VGetWeightedReaders(weight, out);
}
