#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimTreeSingleChild.hpp"
#include "Kyoto/Math/CQuaternion.hpp"

SAdvancementResults CAnimTreeSingleChild::VAdvanceView(const CCharAnimTime& time) {
  return mChild->VAdvanceView(time);
}

CCharAnimTime CAnimTreeSingleChild::VGetTimeRemaining() const {
#if RSTL_RETAIL_CORRUPTION
  return mChild->VGetTimeRemaining();
#else
  return mChild->GetTimeRemaining();
#endif
}

#if RSTL_RETAIL_CORRUPTION
CCharAnimTime CAnimTreeSingleChild::VGetCurrentTime() const {
  return mChild->GetCurrentTime();
}
#endif

bool CAnimTreeSingleChild::VHasOffset(const CSegId& seg) const {
  return mChild->VHasOffset(seg);
}

CVector3f CAnimTreeSingleChild::VGetOffset(const CSegId& seg) const {
  return mChild->VGetOffset(seg);
}

CQuaternion CAnimTreeSingleChild::VGetRotation(const CSegId& seg) const {
  return mChild->VGetRotation(seg);
}

void CAnimTreeSingleChild::VGetSegStatementSet(const CSegIdList& list,
                                               CSegStatementSet& setOut) const {
  mChild->VGetSegStatementSet(list, setOut);
}

void CAnimTreeSingleChild::VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                                               const CCharAnimTime& time) const {
  mChild->VGetSegStatementSet(list, setOut, time);
}

#if !RSTL_PRIME1
void CAnimTreeSingleChild::VGetJointData_Linear(const CCharLayoutInfo& layout,
                                                CJointData_LinearStorage& data,
                                                const CCharAnimTime& time) const {
  mChild->VGetJointData_Linear(layout, data, time);
}

void CAnimTreeSingleChild::VGetJointData_Linear(const CCharLayoutInfo& layout,
                                                CJointData_LinearStorage& data) const {
  mChild->VGetJointData_Linear(layout, data);
}
#endif

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeSingleChild::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                           uint capacity, uint iterator, TPOIFilter filter) const {
  return mChild->GetBoolPOIList(time, listOut, capacity, iterator, filter);
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeSingleChild::VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
  return mChild->GetInt32POIList(time, listOut, capacity, iterator, filter);
}
#endif

uint CAnimTreeSingleChild::VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                               uint capacity, uint iterator,
                                               TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mChild->VGetParticlePOIList(time, listOut, capacity, iterator, filter);
#else
  return mChild->GetParticlePOIList(time, listOut, capacity, iterator, filter);
#endif
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeSingleChild::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
  return mChild->GetSoundPOIList(time, listOut, capacity, iterator, filter);
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeSingleChild::VGetAssetSoundPOIList(const CCharAnimTime& time,
                                                 CAssetSoundPOINode* listOut, uint capacity,
                                                 uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mChild->VGetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
#else
  return mChild->GetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
#endif
}

uint CAnimTreeSingleChild::VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mChild->VGetAssetPOIList(time, listOut, capacity, iterator, filter);
#else
  return mChild->GetAssetPOIList(time, listOut, capacity, iterator, filter);
#endif
}
#endif

#if !RSTL_RETAIL_CORRUPTION
bool CAnimTreeSingleChild::VGetBoolPOIState(TPOIName name) const {
  return mChild->VGetBoolPOIState(name);
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
s32 CAnimTreeSingleChild::VGetInt32POIState(TPOIName name) const {
  return mChild->VGetInt32POIState(name);
}
#endif

CParticleData::EParentedMode CAnimTreeSingleChild::VGetParticlePOIState(TPOIName name) const {
  return mChild->VGetParticlePOIState(name);
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeSingleChild::VGetNumDirectChildren() const { return 1; }
#endif

uint CAnimTreeSingleChild::VGetNumChildren() const { return mChild->VGetNumChildren() + 1; }

#if RSTL_KYOTO_ANIMATION_ASSET_SETS

rstl::rc_ptr< CAnimTreeNode > CAnimTreeSingleChild::VGetDirectChild(uint index) const {
  if (index == 0) {
    return mChild;
  }
  return rstl::rc_ptr< CAnimTreeNode >(nullptr);
}
#endif

#if RSTL_RETAIL_CORRUPTION
float CAnimTreeSingleChild::VGetPhase() const {
  return mChild->VGetPhase();
}
#endif

void CAnimTreeSingleChild::VSetPhase(float phase) { mChild->VSetPhase(phase); }

SAdvancementResults
CAnimTreeSingleChild::VGetAdvancementResults(const CCharAnimTime& time,
                                             const CCharAnimTime& startOffset) const {
  return mChild->VGetAdvancementResults(time, startOffset);
}

#if RSTL_RETAIL_CORRUPTION
SAdvancementResults CAnimTreeSingleChild::VGetRootAdvancementResults(
    const CCharAnimTime& time, const CCharAnimTime& startOffset) const {
  return mChild->VGetRootAdvancementResults(time, startOffset);
}
#endif

void CAnimTreeSingleChild::VGetWeightedReaders(
    float weight, rstl::reserved_vector< rstl::pair< float, IAnimReader* >, 16 >& out) const {
  mChild->VGetWeightedReaders(weight, out);
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS

const CVisibilityAnimationDataReader*
CAnimTreeSingleChild::VGetVisibilityDataAtCurrentTime() const {
  return mChild->GetVisibilityDataAtCurrentTime();
}

const CVisibilityAnimationDataReader*
CAnimTreeSingleChild::VGetVisibilityDataAtTime(const CCharAnimTime& time) const {
  return mChild->GetVisibilityDataAtTime(time);
}
#endif
