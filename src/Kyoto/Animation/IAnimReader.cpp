#include "Kyoto/Animation/IAnimReader.hpp"
#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"
#include "rstl/RstlVersions.h"

IAnimReader::~IAnimReader() {}

rstl::optional_object< rstl::ownership_transfer< IAnimReader > > IAnimReader::VSimplified() {
  return rstl::optional_object_null();
}

SAdvancementResults IAnimReader::VGetAdvancementResults(const CCharAnimTime& time,
                                                        const CCharAnimTime&) const {
  return SAdvancementResults::RemainderOnly(time);
}

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
;
#endif
#endif

uint IAnimReader::GetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                                 uint iterator, TPOIFilter filter) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  if (time.GreaterThanZero()) {
    return VGetBoolPOIList(time, listOut, capacity, iterator, filter);
  }
  return 0;
#else
  return time.GreaterThanZero() ? VGetBoolPOIList(time, listOut, capacity, iterator, filter) : 0;
#endif
}

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint IAnimReader::GetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                                  uint iterator, TPOIFilter filter) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  if (time.GreaterThanZero()) {
    return VGetInt32POIList(time, listOut, capacity, iterator, filter);
  }
  return 0;
#else
  return time.GreaterThanZero() ? VGetInt32POIList(time, listOut, capacity, iterator, filter) : 0;
#endif
}
#endif

uint IAnimReader::GetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                     uint capacity, uint iterator, TPOIFilter filter) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  if (time.GreaterThanZero()) {
    return VGetParticlePOIList(time, listOut, capacity, iterator, filter);
  }
  return 0;
#else
  return time.GreaterThanZero() ? VGetParticlePOIList(time, listOut, capacity, iterator, filter)
                                : 0;
#endif
}

uint IAnimReader::GetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                                  uint iterator, TPOIFilter filter) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  if (time.GreaterThanZero()) {
    return VGetSoundPOIList(time, listOut, capacity, iterator, filter);
  }
  return 0;
#else
  return time.GreaterThanZero() ? VGetSoundPOIList(time, listOut, capacity, iterator, filter) : 0;
#endif
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint IAnimReader::GetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut,
                                       uint capacity, uint iterator, TPOIFilter filter) const {
  return time.GreaterThanZero() ? VGetAssetSoundPOIList(time, listOut, capacity, iterator, filter)
                                : 0;
}

uint IAnimReader::GetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                                  uint iterator, TPOIFilter filter) const {
  return time.GreaterThanZero() ? VGetAssetPOIList(time, listOut, capacity, iterator, filter) : 0;
}
#endif

bool IAnimReader::IsCAnimTreeNode() const { return false; }

#if !RSTL_PRIME1
void IAnimReader::VGetJointData_Linear(const CCharLayoutInfo&, CJointData_LinearStorage&,
                                       const CCharAnimTime&) const {
  RS_VERIFY_THROW(172, false, false, "Function not yet impletemented.");
}

void IAnimReader::VGetJointData_Linear(const CCharLayoutInfo&, CJointData_LinearStorage&) const {
  RS_VERIFY_THROW(181, false, false, "Function not yet impletemented.");
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
const CVisibilityAnimationDataReader* IAnimReader::GetVisibilityDataAtCurrentTime() const {
  return VGetVisibilityDataAtCurrentTime();
}

const CVisibilityAnimationDataReader*
IAnimReader::GetVisibilityDataAtTime(const CCharAnimTime& time) const {
  return VGetVisibilityDataAtTime(time);
}
#endif
