#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimTreeAnimReaderContainer.hpp"

SAdvancementResults CAnimTreeAnimReaderContainer::VAdvanceView(const CCharAnimTime& time) {
  return mReader->VAdvanceView(time);
}

CCharAnimTime CAnimTreeAnimReaderContainer::VGetTimeRemaining() const {
#if RSTL_RETAIL_CORRUPTION
  return mReader->VGetTimeRemaining();
#else
  return mReader->GetTimeRemaining();
#endif
}

#if RSTL_RETAIL_CORRUPTION
CCharAnimTime CAnimTreeAnimReaderContainer::VGetCurrentTime() const {
  return mReader->GetCurrentTime();
}
#endif

CSteadyStateAnimInfo CAnimTreeAnimReaderContainer::VGetSteadyStateAnimInfo() const {
  return mReader->GetSteadyStateAnimInfo();
}

bool CAnimTreeAnimReaderContainer::VHasOffset(const CSegId& seg) const {
  return mReader->VHasOffset(seg);
}

CVector3f CAnimTreeAnimReaderContainer::VGetOffset(const CSegId& seg) const {
  return mReader->VGetOffset(seg);
}

CQuaternion CAnimTreeAnimReaderContainer::VGetRotation(const CSegId& seg) const {
  return mReader->VGetRotation(seg);
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeAnimReaderContainer::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                                   uint capacity, uint iterator,
                                                   TPOIFilter filter) const {
  return mReader->GetBoolPOIList(time, listOut, capacity, iterator, filter);
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeAnimReaderContainer::VGetInt32POIList(const CCharAnimTime& time,
                                                    CInt32POINode* listOut, uint capacity,
                                                    uint iterator, TPOIFilter filter) const {
  return mReader->GetInt32POIList(time, listOut, capacity, iterator, filter);
}
#endif

uint CAnimTreeAnimReaderContainer::VGetParticlePOIList(const CCharAnimTime& time,
                                                       CParticlePOINode* listOut, uint capacity,
                                                       uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mReader->VGetParticlePOIList(time, listOut, capacity, iterator, filter);
#else
  return mReader->GetParticlePOIList(time, listOut, capacity, iterator, filter);
#endif
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimTreeAnimReaderContainer::VGetSoundPOIList(const CCharAnimTime& time,
                                                    CSoundPOINode* listOut, uint capacity,
                                                    uint iterator, TPOIFilter filter) const {
  return mReader->GetSoundPOIList(time, listOut, capacity, iterator, filter);
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimTreeAnimReaderContainer::VGetAssetSoundPOIList(const CCharAnimTime& time,
                                                         CAssetSoundPOINode* listOut, uint capacity,
                                                         uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mReader->VGetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
#else
  return mReader->GetAssetSoundPOIList(time, listOut, capacity, iterator, filter);
#endif
}

uint CAnimTreeAnimReaderContainer::VGetAssetPOIList(const CCharAnimTime& time,
                                                    CAssetPOINode* listOut, uint capacity,
                                                    uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
  return mReader->VGetAssetPOIList(time, listOut, capacity, iterator, filter);
#else
  return mReader->GetAssetPOIList(time, listOut, capacity, iterator, filter);
#endif
}
#endif

#if !RSTL_RETAIL_CORRUPTION
bool CAnimTreeAnimReaderContainer::VGetBoolPOIState(TPOIName name) const {
  return mReader->VGetBoolPOIState(name);
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
s32 CAnimTreeAnimReaderContainer::VGetInt32POIState(TPOIName name) const {
  return mReader->VGetInt32POIState(name);
}
#endif

CParticleData::EParentedMode
CAnimTreeAnimReaderContainer::VGetParticlePOIState(TPOIName name) const {
  return mReader->VGetParticlePOIState(name);
}

void CAnimTreeAnimReaderContainer::VGetSegStatementSet(const CSegIdList& list,
                                                       CSegStatementSet& setOut) const {
  mReader->VGetSegStatementSet(list, setOut);
}

void CAnimTreeAnimReaderContainer::VGetSegStatementSet(const CSegIdList& list,
                                                       CSegStatementSet& setOut,
                                                       const CCharAnimTime& time) const {
  mReader->VGetSegStatementSet(list, setOut, time);
}

#if !RSTL_PRIME1
void CAnimTreeAnimReaderContainer::VGetJointData_Linear(const CCharLayoutInfo& layout,
                                                        CJointData_LinearStorage& data,
                                                        const CCharAnimTime& time) const {
  mReader->VGetJointData_Linear(layout, data, time);
}

void CAnimTreeAnimReaderContainer::VGetJointData_Linear(const CCharLayoutInfo& layout,
                                                        CJointData_LinearStorage& data) const {
  mReader->VGetJointData_Linear(layout, data);
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS

const CVisibilityAnimationDataReader*
CAnimTreeAnimReaderContainer::VGetVisibilityDataAtCurrentTime() const {
  return mReader->GetVisibilityDataAtCurrentTime();
}

const CVisibilityAnimationDataReader*
CAnimTreeAnimReaderContainer::VGetVisibilityDataAtTime(const CCharAnimTime& time) const {
  return mReader->GetVisibilityDataAtTime(time);
}
#endif
#endif

rstl::ownership_transfer< IAnimReader > CAnimTreeAnimReaderContainer::VClone() const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return rs_new_line(194) CAnimTreeAnimReaderContainer(mReader->Clone(), mPrimitive);
#else
  return rs_new CAnimTreeAnimReaderContainer(mReader->Clone(), mName, mAnimDbIdx);
#endif
}

CAnimTreeEffectiveContribution
CAnimTreeAnimReaderContainer::VGetContributionOfHighestInfluence() const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return CAnimTreeEffectiveContribution(1.f, mPrimitive, mReader->GetSteadyStateAnimInfo(),
                                        mReader->VGetTimeRemaining());
#else
  return CAnimTreeEffectiveContribution(1.f, mName, mReader->GetSteadyStateAnimInfo(),
                                        mReader->GetTimeRemaining(), mAnimDbIdx);
#endif
}

rstl::optional_object< rstl::ownership_transfer< IAnimReader > >
CAnimTreeAnimReaderContainer::VSimplified() {
  return rstl::optional_object_null();
}

#if RSTL_RETAIL_CORRUPTION
float CAnimTreeAnimReaderContainer::VGetPhase() const {
  return mReader->VGetPhase();
}
#endif

void CAnimTreeAnimReaderContainer::VSetPhase(float phase) {
  mReader->VSetPhase(phase);
}

SAdvancementResults
CAnimTreeAnimReaderContainer::VGetAdvancementResults(const CCharAnimTime& time,
                                                     const CCharAnimTime& startOffset) const {
  return mReader->VGetAdvancementResults(time, startOffset);
}

#if RSTL_RETAIL_CORRUPTION
SAdvancementResults CAnimTreeAnimReaderContainer::VGetRootAdvancementResults(
    const CCharAnimTime& time, const CCharAnimTime& startOffset) const {
  return mReader->VGetRootAdvancementResults(time, startOffset);
}
#endif

rstl::ncrc_ptr< CAnimTreeNode > CAnimTreeAnimReaderContainer::VGetBestUnblendedChild() const {
  return rstl::ncrc_ptr< CAnimTreeNode >();
}

void CAnimTreeAnimReaderContainer::VGetWeightedReaders(
    float weight, rstl::reserved_vector< rstl::pair< float, IAnimReader* >, 16 >& out) const {
  out.push_back(rstl::pair< float, IAnimReader* >(weight, const_cast< IAnimReader* >(&*mReader)));
}
