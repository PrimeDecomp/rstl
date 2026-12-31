#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"
#include "Kyoto/Animation/CAnimSourceReaderBase.hpp"

#include "Kyoto/Animation/CBoolPOINode.hpp"
#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Animation/CParticlePOINode.hpp"
#include "Kyoto/Animation/CSoundPOINode.hpp"
#include "Kyoto/Animation/CAnimPOIData.hpp"

#include "Kyoto/Animation/CSkeletonEventFilters.hpp"
#include "Kyoto/Math/CloseEnough.hpp"
#include "rstl/math.hpp"

#if RSTL_PRIME1
#define NO_POI_NAME rstl::string_l("")
#else
#define NO_POI_NAME CPOINode::skInvalidNameHash
#endif

template < class T >
uint _getPOIList(const CCharAnimTime& time, T* listOut, uint capacity, uint iterator,
                 TPOIFilter filter, const rstl::vector< T >& stream, const CCharAnimTime& curTime,
                 const IAnimSourceInfo& sourceInfo, int passedCount) {
  uint ret = 0;
  if (CAnimSourceReaderBase::HasPOIData(sourceInfo)) {
    int count = stream.size();
    if (count > 0) {
      const CCharAnimTime& duration = sourceInfo.GetAnimationDuration();
      CCharAnimTime totalTime = curTime + time;
      CCharAnimTime endTime = totalTime < duration ? totalTime : duration;
      if (passedCount < count) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
        CCharAnimTime nodeTime(stream[passedCount].GetTime());
        int index = passedCount;
#else
        int index = passedCount;
        const int initialIndex = index;
        CCharAnimTime nodeTime(stream[initialIndex].GetTime());
#endif
        while (index < count && (nodeTime <= endTime ||
                                 (RSTL_KYOTO_ANIMATION_ASSET_SETS &&
                                  close_enough(nodeTime.GetSeconds(), endTime.GetSeconds())))) {
          if (!RSTL_KYOTO_ANIMATION_ASSET_SETS || nodeTime >= curTime) {
            const T& node = stream[index];
            if (PassesPOIFilter(node, filter) && ret + iterator < capacity) {
              listOut[iterator + ret] = T::CopyNodeMinusStartTime(node, curTime);
#if RSTL_RETAIL_CORRUPTION
              listOut[iterator + ret].SetTimeOffset((node.GetTime() - curTime).GetSeconds());
#endif
              ++ret;
            }
          }
          ++index;
          if (index < count) {
            nodeTime = stream[index].GetTime();
          }
        }
      }
    }
  }
  return ret;
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimSourceReaderBase::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
  if (HasPOIData(*mSourceInfo)) {
    return _getPOIList(time, listOut, capacity, iterator, filter, GetPOISource().GetBoolPOIStream(),
                       mCurTime, *mSourceInfo, mPassedBoolCount);
  }
  return 0;
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimSourceReaderBase::VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut,
                                             uint capacity, uint iterator,
                                             TPOIFilter filter) const {
  if (HasPOIData(*mSourceInfo)) {
    return _getPOIList(time, listOut, capacity, iterator, filter,
                       GetPOISource().GetInt32POIStream(), mCurTime, *mSourceInfo, mPassedIntCount);
  }
  return 0;
}
#endif

uint CAnimSourceReaderBase::VGetParticlePOIList(const CCharAnimTime& time,
                                                CParticlePOINode* listOut, uint capacity,
                                                uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
#endif
  if (HasPOIData(*mSourceInfo)) {
    return _getPOIList(time, listOut, capacity, iterator, filter,
                       GetPOISource().GetParticlePOIStream(), mCurTime, *mSourceInfo,
                       mPassedParticleCount);
  }
  return 0;
}

#if !RSTL_RETAIL_CORRUPTION
uint CAnimSourceReaderBase::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                             uint capacity, uint iterator,
                                             TPOIFilter filter) const {
  if (HasPOIData(*mSourceInfo)) {
    return _getPOIList(time, listOut, capacity, iterator, filter,
                       GetPOISource().GetSoundPOIStream(), mCurTime, *mSourceInfo,
                       mPassedSoundCount);
  }
  return 0;
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimSourceReaderBase::VGetAssetSoundPOIList(const CCharAnimTime& time,
                                                  CAssetSoundPOINode* listOut, uint capacity,
                                                  uint iterator, TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
#endif
  return _getPOIList(time, listOut, capacity, iterator, filter, mPOIData->GetAssetSoundPOIStream(),
                     mCurTime, *mSourceInfo, mPassedAssetSoundCount);
}

uint CAnimSourceReaderBase::VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut,
                                             uint capacity, uint iterator,
                                             TPOIFilter filter) const {
#if RSTL_RETAIL_CORRUPTION
  if (!time.GreaterThanZero()) {
    return 0;
  }
#endif
  return _getPOIList(time, listOut, capacity, iterator, filter, mPOIData->GetAssetPOIStream(),
                     mCurTime, *mSourceInfo, mPassedAssetCount);
}
#endif

#if !RSTL_RETAIL_CORRUPTION
bool CAnimSourceReaderBase::VGetBoolPOIState(TPOIName name) const {
  int count = mBoolStates.size();
  for (int i = 0; i < count; ++i)
  {
    if (mBoolStates[i].first == name) {
      return mBoolStates[i].second;
    }
  }
  return false;
}
#endif

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
s32 CAnimSourceReaderBase::VGetInt32POIState(TPOIName name) const {
  int count = mInt32States.size();
  for (int i = 0; i < count; ++i)
  {
    if (mInt32States[i].first == name) {
      return mInt32States[i].second;
    }
  }
  return 0;
}
#endif

CParticleData::EParentedMode CAnimSourceReaderBase::VGetParticlePOIState(TPOIName name) const {
  int count = mParticleStates.size();
  for (int i = 0; i < count; ++i)
  {
    if (mParticleStates[i].first == name) {
      return mParticleStates[i].second;
    }
  }
  return CParticleData::kPM_Initial;
}

void CAnimSourceReaderBase::UpdatePOIStates() {
#if RSTL_PRIME1
  const IAnimSourceInfo& pois = AnimSource();
#else
  const CAnimPOIData& pois = *mPOIData;
#endif
#if !RSTL_RETAIL_CORRUPTION
  const rstl::vector< CBoolPOINode >& boolNodes = pois.GetBoolPOIStream();
  const rstl::vector< CInt32POINode >& int32Nodes = pois.GetInt32POIStream();
#endif
  const rstl::vector< CParticlePOINode >& particleNodes = pois.GetParticlePOIStream();
#if !RSTL_RETAIL_CORRUPTION
  const rstl::vector< CSoundPOINode >& soundNodes = pois.GetSoundPOIStream();

  int boolCount = boolNodes.size();
  int int32Count = int32Nodes.size();
#endif
  int particleCount = particleNodes.size();
#if !RSTL_RETAIL_CORRUPTION
  int soundCount = soundNodes.size();
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::vector< CAssetSoundPOINode >& assetSoundNodes = pois.GetAssetSoundPOIStream();
  const rstl::vector< CAssetPOINode >& assetNodes = pois.GetAssetPOIStream();
  int assetSoundCount = assetSoundNodes.size();
  int assetCount = assetNodes.size();
#endif

#if !RSTL_RETAIL_CORRUPTION
  while (mPassedBoolCount < boolCount && boolNodes[mPassedBoolCount].GetTime() <= mCurTime) {
    const CBoolPOINode& node = boolNodes[mPassedBoolCount];
    int index = node.GetIndex();
    if (index >= 0 && (RSTL_PRIME1 || index < mBoolStates.size())) {
      mBoolStates[index] =
          rstl::pair< TStoredPOIName, bool >(mBoolStates[index].first, node.GetValue());
    }
    ++mPassedBoolCount;
  }
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  while (mPassedIntCount < int32Count && int32Nodes[mPassedIntCount].GetTime() <= mCurTime) {
    const CInt32POINode& node = int32Nodes[mPassedIntCount];
    int index = node.GetIndex();
    if (index >= 0 && (RSTL_PRIME1 || index < mInt32States.size())) {
      mInt32States[index] =
          rstl::pair< TStoredPOIName, int >(mInt32States[index].first, node.GetValue());
    }
    ++mPassedIntCount;
  }
#endif
  while (mPassedParticleCount < particleCount &&
         (particleNodes[mPassedParticleCount].GetTime() <= mCurTime ||
          (RSTL_KYOTO_ANIMATION_ASSET_SETS &&
           close_enough(particleNodes[mPassedParticleCount].GetTime().GetSeconds(),
                        mCurTime.GetSeconds())))) {
    const CParticlePOINode& node = particleNodes[mPassedParticleCount];
    int index = node.GetIndex();
    if (index >= 0 && (RSTL_PRIME1 || index < mParticleStates.size())) {
      mParticleStates[index] = rstl::pair< TStoredPOIName, CParticleData::EParentedMode >(
          mParticleStates[index].first, node.GetParentedMode());
    }
    ++mPassedParticleCount;
  }
#if !RSTL_RETAIL_CORRUPTION
  while (mPassedSoundCount < soundCount &&
         (soundNodes[mPassedSoundCount].GetTime() <= mCurTime ||
          (RSTL_KYOTO_ANIMATION_ASSET_SETS &&
           close_enough(soundNodes[mPassedSoundCount].GetTime().GetSeconds(),
                        mCurTime.GetSeconds())))) {
    ++mPassedSoundCount;
  }
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  while (mPassedAssetSoundCount < assetSoundCount &&
         (assetSoundNodes[mPassedAssetSoundCount].GetTime() <= mCurTime
          || close_enough(assetSoundNodes[mPassedAssetSoundCount].GetTime().GetSeconds(),
                          mCurTime.GetSeconds())
              )) {
    ++mPassedAssetSoundCount;
  }
  while (mPassedAssetCount < assetCount &&
         (assetNodes[mPassedAssetCount].GetTime() <= mCurTime
          ||
          close_enough(assetNodes[mPassedAssetCount].GetTime().GetSeconds(), mCurTime.GetSeconds())
              )) {
    ++mPassedAssetCount;
  }
#endif
}

#if !RSTL_RETAIL_CORRUPTION
rstl::set< rstl::pair< TStoredPOIName, int > > CAnimSourceReaderBase::GetUniqueBoolPOIs() const {
  const rstl::vector< CBoolPOINode >& nodes = GetPOISource().GetBoolPOIStream();
  const int count = nodes.size();
  rstl::set< rstl::pair< TStoredPOIName, int > > result;
  for (int i = 0; i < count; ++i) {
    const CBoolPOINode& node = nodes[i];
    if (node.GetSaveState()) {
      result.insert(rstl::pair< TStoredPOIName, int >(node.GetStoredName(), node.GetIndex()));
    }
  }
  return result;
}

rstl::set< rstl::pair< TStoredPOIName, int > > CAnimSourceReaderBase::GetUniqueInt32POIs() const {
  const rstl::vector< CInt32POINode >& nodes = GetPOISource().GetInt32POIStream();
  const int count = nodes.size();
  rstl::set< rstl::pair< TStoredPOIName, int > > result;
  for (int i = 0; i < count; ++i) {
    const CInt32POINode& node = nodes[i];
    if (node.GetSaveState()) {
      result.insert(rstl::pair< TStoredPOIName, int >(node.GetStoredName(), node.GetIndex()));
    }
  }
  return result;
}
#endif

rstl::set< rstl::pair< TStoredPOIName, int > >
CAnimSourceReaderBase::GetUniqueParticlePOIs() const {
  const rstl::vector< CParticlePOINode >& nodes = GetPOISource().GetParticlePOIStream();
  const int count = nodes.size();
  rstl::set< rstl::pair< TStoredPOIName, int > > result;
  for (int i = 0; i < count; ++i) {
    const CParticlePOINode& node = nodes[i];
    if (node.GetSaveState()) {
      result.insert(rstl::pair< TStoredPOIName, int >(node.GetStoredName(), node.GetIndex()));
    }
  }
  return result;
}

void CAnimSourceReaderBase::PostConstruct(const CCharAnimTime& time) {
  ResetPassedPOICounts();
  const IAnimSourceInfo& sourceInfo = AnimSource();
#if RSTL_PRIME1
  if (HasPOIData(sourceInfo)) {
#endif
#if !RSTL_RETAIL_CORRUPTION
    const rstl::set< rstl::pair< TStoredPOIName, int > > boolPOIs = GetUniqueBoolPOIs();
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    const rstl::set< rstl::pair< TStoredPOIName, int > > int32POIs = GetUniqueInt32POIs();
#endif
    const rstl::set< rstl::pair< TStoredPOIName, int > > particlePOIs = GetUniqueParticlePOIs();
#if !RSTL_RETAIL_CORRUPTION
    int boolCount = boolPOIs.size();
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    int int32Count = int32POIs.size();
#endif
    int particleCount = particlePOIs.size();
#if !RSTL_RETAIL_CORRUPTION
    mBoolStates.resize(boolCount, rstl::pair< TStoredPOIName, bool >(NO_POI_NAME, false));
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    mInt32States.resize(int32Count, rstl::pair< TStoredPOIName, int >(NO_POI_NAME, 0));
#endif
    mParticleStates.resize(particleCount,
                           rstl::pair< TStoredPOIName, CParticleData::EParentedMode >(
                               NO_POI_NAME, CParticleData::kPM_Initial));
#if !RSTL_RETAIL_CORRUPTION
    for (rstl::set< rstl::pair< TStoredPOIName, int > >::const_iterator it = boolPOIs.begin(),
                                                                        end = boolPOIs.end();
         it != end;) {
      TStoredPOIName name = it->first;
      int index = it->second;
      if (RSTL_PRIME1 || (index >= 0 && index < mBoolStates.size())) {
        mBoolStates[index] = rstl::pair< TStoredPOIName, bool >(name, false);
      }
      ++it;
    }
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    for (rstl::set< rstl::pair< TStoredPOIName, int > >::const_iterator it = int32POIs.begin(),
                                                                        end = int32POIs.end();
         it != end;) {
      TStoredPOIName name = it->first;
      int index = it->second;
      if (RSTL_PRIME1 || (index >= 0 && index < mInt32States.size())) {
        mInt32States[index] = rstl::pair< TStoredPOIName, int >(name, 0);
      }
      ++it;
    }
#endif
    for (rstl::set< rstl::pair< TStoredPOIName, int > >::const_iterator it = particlePOIs.begin(),
                                                                        end = particlePOIs.end();
         it != end;) {
      TStoredPOIName name = it->first;
      int index = it->second;
      if (RSTL_PRIME1 || (index >= 0 && index < mParticleStates.size())) {
        mParticleStates[index] = rstl::pair< TStoredPOIName, CParticleData::EParentedMode >(
            name, CParticleData::kPM_Initial);
      }
      ++it;
    }
#if RSTL_PRIME1
  }
#endif
  CCharAnimTime remaining = time;
  if (remaining.GreaterThanZero()) {
    while (remaining.GreaterThanZero()) {
      remaining = VAdvanceView(remaining).GetRemainder();
    }
  } else if (HasPOIData(sourceInfo)) {
    UpdatePOIStates();
    if (!time.GreaterThanZero()) {
      ResetPassedPOICounts();
    }
  }
}

#if RSTL_RETAIL_CORRUPTION
CCharAnimTime CAnimSourceReaderBase::VGetCurrentTime() const {
  return mCurTime;
}
#endif
