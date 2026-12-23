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
#if RSTL_PRIME1
  if (sourceInfo.HasPOIData())
#endif
  {
    int count = stream.size();
    if (count > 0) {
      const CCharAnimTime& duration = sourceInfo.GetAnimationDuration();
      CCharAnimTime totalTime = curTime + time;
#if RSTL_PRIME1
      CCharAnimTime endTime = rstl::min_val(duration, totalTime);
#else
      CCharAnimTime endTime = rstl::min_val< const CCharAnimTime& >(duration, totalTime);
#endif
      if (passedCount < count) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
        CCharAnimTime nodeTime(stream[passedCount].GetTime());
        int index = passedCount;
#else
        int index = passedCount;
        const int initialIndex = index;
        CCharAnimTime nodeTime(stream[initialIndex].GetTime());
#endif
        while (index < count && (nodeTime <= endTime
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                                 || close_enough(nodeTime.GetSeconds(), endTime.GetSeconds())
#endif
                                     )) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
          if (nodeTime >= curTime)
#endif
          {
            const T& node = stream[index];
            if (PassesPOIFilter(node, filter) && ret + iterator < capacity) {
              listOut[iterator + ret] = T::CopyNodeMinusStartTime(node, curTime);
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

uint CAnimSourceReaderBase::VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut,
                                            uint capacity, uint iterator, TPOIFilter filter) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  if (mSourceInfo->HasPOIData()) {
    const IAnimSourceInfo& sourceInfo = AnimSource();
    const rstl::vector< CBoolPOINode >& stream = sourceInfo.GetBoolPOIStream();
    return _getPOIList(time, listOut, capacity, iterator, filter, stream, mCurTime, sourceInfo,
                       mPassedBoolCount);
  }
  return 0;
#else
  return _getPOIList(time, listOut, capacity, iterator, filter, mPOIData->GetBoolPOIStream(),
                     mCurTime, *mSourceInfo, mPassedBoolCount);
#endif
}

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimSourceReaderBase::VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut,
                                             uint capacity, uint iterator,
                                             TPOIFilter filter) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  if (mSourceInfo->HasPOIData()) {
    const IAnimSourceInfo& sourceInfo = AnimSource();
    const rstl::vector< CInt32POINode >& stream = sourceInfo.GetInt32POIStream();
    return _getPOIList(time, listOut, capacity, iterator, filter, stream, mCurTime, sourceInfo,
                       mPassedIntCount);
  }
  return 0;
#else
  return _getPOIList(time, listOut, capacity, iterator, filter, mPOIData->GetInt32POIStream(),
                     mCurTime, *mSourceInfo, mPassedIntCount);
#endif
}
#endif

uint CAnimSourceReaderBase::VGetParticlePOIList(const CCharAnimTime& time,
                                                CParticlePOINode* listOut, uint capacity,
                                                uint iterator, TPOIFilter filter) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  if (mSourceInfo->HasPOIData()) {
    const IAnimSourceInfo& sourceInfo = AnimSource();
    const rstl::vector< CParticlePOINode >& stream = sourceInfo.GetParticlePOIStream();
    return _getPOIList(time, listOut, capacity, iterator, filter, stream, mCurTime, sourceInfo,
                       mPassedParticleCount);
  }
  return 0;
#else
  return _getPOIList(time, listOut, capacity, iterator, filter, mPOIData->GetParticlePOIStream(),
                     mCurTime, *mSourceInfo, mPassedParticleCount);
#endif
}

uint CAnimSourceReaderBase::VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut,
                                             uint capacity, uint iterator,
                                             TPOIFilter filter) const {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  if (mSourceInfo->HasPOIData()) {
    const IAnimSourceInfo& sourceInfo = AnimSource();
    const rstl::vector< CSoundPOINode >& stream = sourceInfo.GetSoundPOIStream();
    return _getPOIList(time, listOut, capacity, iterator, filter, stream, mCurTime, sourceInfo,
                       mPassedSoundCount);
  }
  return 0;
#else
  return _getPOIList(time, listOut, capacity, iterator, filter, mPOIData->GetSoundPOIStream(),
                     mCurTime, *mSourceInfo, mPassedSoundCount);
#endif
}

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
uint CAnimSourceReaderBase::VGetAssetSoundPOIList(const CCharAnimTime& time,
                                                  CAssetSoundPOINode* listOut, uint capacity,
                                                  uint iterator, TPOIFilter filter) const {
  return _getPOIList(time, listOut, capacity, iterator, filter, mPOIData->GetAssetSoundPOIStream(),
                     mCurTime, *mSourceInfo, mPassedAssetSoundCount);
}

uint CAnimSourceReaderBase::VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut,
                                             uint capacity, uint iterator,
                                             TPOIFilter filter) const {
  return _getPOIList(time, listOut, capacity, iterator, filter, mPOIData->GetAssetPOIStream(),
                     mCurTime, *mSourceInfo, mPassedAssetCount);
}
#endif

bool CAnimSourceReaderBase::VGetBoolPOIState(TPOIName name) const {
#if RSTL_PRIME1
  int count = mBoolStates.size();
  for (int i = 0; i < count; ++i)
#else
  for (int i = 0; i < mBoolStates.size(); ++i)
#endif
  {
    if (mBoolStates[i].first == name) {
      return mBoolStates[i].second;
    }
  }
  return false;
}

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
s32 CAnimSourceReaderBase::VGetInt32POIState(TPOIName name) const {
#if RSTL_PRIME1
  int count = mInt32States.size();
  for (int i = 0; i < count; ++i)
#else
  for (int i = 0; i < mInt32States.size(); ++i)
#endif
  {
    if (mInt32States[i].first == name) {
      return mInt32States[i].second;
    }
  }
  return 0;
}
#endif

CParticleData::EParentedMode CAnimSourceReaderBase::VGetParticlePOIState(TPOIName name) const {
#if RSTL_PRIME1
  int count = mParticleStates.size();
  for (int i = 0; i < count; ++i)
#else
  for (int i = 0; i < mParticleStates.size(); ++i)
#endif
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
  const rstl::vector< CBoolPOINode >& boolNodes = pois.GetBoolPOIStream();
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::vector< CInt32POINode >& int32Nodes = pois.GetInt32POIStream();
#endif
  const rstl::vector< CParticlePOINode >& particleNodes = pois.GetParticlePOIStream();
  const rstl::vector< CSoundPOINode >& soundNodes = pois.GetSoundPOIStream();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::vector< CAssetSoundPOINode >& assetSoundNodes = pois.GetAssetSoundPOIStream();
  const rstl::vector< CAssetPOINode >& assetNodes = pois.GetAssetPOIStream();
#endif

  int boolCount = boolNodes.size();
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  int int32Count = int32Nodes.size();
#endif
  int particleCount = particleNodes.size();
  int soundCount = soundNodes.size();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  int assetSoundCount = assetSoundNodes.size();
  int assetCount = assetNodes.size();
#endif

  while (mPassedBoolCount < boolCount && boolNodes[mPassedBoolCount].GetTime() <= mCurTime) {
    const CBoolPOINode& node = boolNodes[mPassedBoolCount];
    int index = node.GetIndex();
    if (index >= 0
#if !RSTL_PRIME1
        && index < mBoolStates.size()
#endif
    ) {
      mBoolStates[index] =
          rstl::pair< TStoredPOIName, bool >(mBoolStates[index].first, node.GetValue());
    }
    ++mPassedBoolCount;
  }
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  while (mPassedIntCount < int32Count && int32Nodes[mPassedIntCount].GetTime() <= mCurTime) {
    const CInt32POINode& node = int32Nodes[mPassedIntCount];
    int index = node.GetIndex();
    if (index >= 0
#if !RSTL_PRIME1
        && index < mInt32States.size()
#endif
    ) {
      mInt32States[index] =
          rstl::pair< TStoredPOIName, int >(mInt32States[index].first, node.GetValue());
    }
    ++mPassedIntCount;
  }
#endif
  while (mPassedParticleCount < particleCount &&
         (particleNodes[mPassedParticleCount].GetTime() <= mCurTime
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
          || close_enough(particleNodes[mPassedParticleCount].GetTime().GetSeconds(),
                          mCurTime.GetSeconds())
#endif
              )) {
    const CParticlePOINode& node = particleNodes[mPassedParticleCount];
    int index = node.GetIndex();
    if (index >= 0
#if !RSTL_PRIME1
        && index < mParticleStates.size()
#endif
    ) {
      mParticleStates[index] = rstl::pair< TStoredPOIName, CParticleData::EParentedMode >(
          mParticleStates[index].first, node.GetParentedMode());
    }
    ++mPassedParticleCount;
  }
  while (mPassedSoundCount < soundCount &&
         (soundNodes[mPassedSoundCount].GetTime() <= mCurTime
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
          ||
          close_enough(soundNodes[mPassedSoundCount].GetTime().GetSeconds(), mCurTime.GetSeconds())
#endif
              )) {
    ++mPassedSoundCount;
  }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  while (mPassedAssetSoundCount < assetSoundCount &&
         (assetSoundNodes[mPassedAssetSoundCount].GetTime() <= mCurTime
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
          || close_enough(assetSoundNodes[mPassedAssetSoundCount].GetTime().GetSeconds(),
                          mCurTime.GetSeconds())
#endif
              )) {
    ++mPassedAssetSoundCount;
  }
  while (mPassedAssetCount < assetCount &&
         (assetNodes[mPassedAssetCount].GetTime() <= mCurTime
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
          ||
          close_enough(assetNodes[mPassedAssetCount].GetTime().GetSeconds(), mCurTime.GetSeconds())
#endif
              )) {
    ++mPassedAssetCount;
  }
#endif
}

rstl::set< rstl::pair< TStoredPOIName, int > > CAnimSourceReaderBase::GetUniqueBoolPOIs() const {
#if RSTL_PRIME1
  const rstl::vector< CBoolPOINode >& nodes = mSourceInfo->GetBoolPOIStream();
#else
  const rstl::vector< CBoolPOINode >& nodes = mPOIData->GetBoolPOIStream();
#endif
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

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
rstl::set< rstl::pair< TStoredPOIName, int > > CAnimSourceReaderBase::GetUniqueInt32POIs() const {
#if RSTL_PRIME1
  const rstl::vector< CInt32POINode >& nodes = mSourceInfo->GetInt32POIStream();
#else
  const rstl::vector< CInt32POINode >& nodes = mPOIData->GetInt32POIStream();
#endif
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
#if RSTL_PRIME1
  const rstl::vector< CParticlePOINode >& nodes = mSourceInfo->GetParticlePOIStream();
#else
  const rstl::vector< CParticlePOINode >& nodes = mPOIData->GetParticlePOIStream();
#endif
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
  mPassedBoolCount = 0;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  mPassedIntCount = 0;
#endif
  mPassedParticleCount = 0;
  mPassedSoundCount = 0;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  mPassedAssetSoundCount = 0;
  mPassedAssetCount = 0;
#endif
#if RSTL_PRIME1
  const IAnimSourceInfo& sourceInfo = AnimSource();
  if (sourceInfo.HasPOIData()) {
#endif
    const rstl::set< rstl::pair< TStoredPOIName, int > > boolPOIs = GetUniqueBoolPOIs();
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    const rstl::set< rstl::pair< TStoredPOIName, int > > int32POIs = GetUniqueInt32POIs();
#endif
    const rstl::set< rstl::pair< TStoredPOIName, int > > particlePOIs = GetUniqueParticlePOIs();
    int boolCount = boolPOIs.size();
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    int int32Count = int32POIs.size();
#endif
    int particleCount = particlePOIs.size();
    mBoolStates.resize(boolCount, rstl::pair< TStoredPOIName, bool >(NO_POI_NAME, false));
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    mInt32States.resize(int32Count, rstl::pair< TStoredPOIName, int >(NO_POI_NAME, 0));
#endif
    mParticleStates.resize(particleCount,
                           rstl::pair< TStoredPOIName, CParticleData::EParentedMode >(
                               NO_POI_NAME, CParticleData::kPM_Initial));
    for (rstl::set< rstl::pair< TStoredPOIName, int > >::const_iterator it = boolPOIs.begin(),
                                                                        end = boolPOIs.end();
         it != end;) {
      TStoredPOIName name = it->first;
      int index = it->second;
#if !RSTL_PRIME1
      if (index >= 0 && index < mBoolStates.size())
#endif
      {
        mBoolStates[index] = rstl::pair< TStoredPOIName, bool >(name, false);
      }
      ++it;
    }
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    for (rstl::set< rstl::pair< TStoredPOIName, int > >::const_iterator it = int32POIs.begin(),
                                                                        end = int32POIs.end();
         it != end;) {
      TStoredPOIName name = it->first;
      int index = it->second;
#if !RSTL_PRIME1
      if (index >= 0 && index < mInt32States.size())
#endif
      {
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
#if !RSTL_PRIME1
      if (index >= 0 && index < mParticleStates.size())
#endif
      {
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
  } else
#if RSTL_PRIME1
      if (sourceInfo.HasPOIData())
#endif
  {
    UpdatePOIStates();
    if (!time.GreaterThanZero()) {
      mPassedBoolCount = 0;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
      mPassedIntCount = 0;
#endif
      mPassedParticleCount = 0;
      mPassedSoundCount = 0;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      mPassedAssetSoundCount = 0;
      mPassedAssetCount = 0;
#endif
    }
  }
}
