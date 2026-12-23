#include "Kyoto/Animation/CCharacterAudioManager.hpp"

#include "Corruption/MetroidPrime/CAnimData.hpp"
#include "Kyoto/Animation/CAssetSoundPOINode.hpp"
#include "Kyoto/Audio/CAudioSoundEffect.hpp"
#include "Kyoto/Math/CTransform4f.hpp"

CCharacterAudioManager::SActiveSound::SActiveSound(const CAssetSoundPOINode& poi,
                                                   const CTransform4f& worldTransform,
                                                   const CAnimData& animData, int areaId,
                                                   const TLockedToken< CAudioSoundEffect >& sound,
                                                   int index)
: mSoundAsset(poi.GetSoundAsset())
, mIndex(index)
, mVolumeEvaluator(poi.GetVolumeEvaluator())
, mPitchEvaluator(poi.GetPitchEvaluator())
, mLocator(poi.GetSegId())
, mAreaId(areaId)
, mPriority(-3.402823466e38f)
, mExclusive(false) {
  const int flags = poi.GetFlags();
  const CTransform4f transform =
      worldTransform * animData.GetLocatorTransform(mLocator, true, nullptr);
  if ((flags & 0x40000000) > 0) {
    mHandle = sound->PlayPanned(areaId, 1.f, 0.f);
  } else {
    mHandle = sound->PlaySpatial(areaId, transform.GetTranslation(), 1.f);
  }
  mExclusive = mHandle.IsExclusiveCharacterSound();
  mPriority = mHandle.GetCharacterSoundPriority();
}

void CCharacterAudioManager::SActiveSound::Update(float dt, const CAnimData& animData,
                                                  const CTransform4f& worldTransform) {
  const float time = mHandle.GetElapsedSeconds();
  if (mVolumeEvaluator) {
    mHandle.SetVolume(mVolumeEvaluator->Evaluate(time));
  }
  if (mPitchEvaluator) {
    mHandle.SetPitchBend(mPitchEvaluator->Evaluate(time));
  }
  const CTransform4f transform =
      worldTransform * animData.GetLocatorTransform(mLocator, true, nullptr);
  mHandle.SetPosition(transform.GetTranslation());
}

void CCharacterAudioManager::SActiveSound::Stop() { mHandle.StopWithFade(); }

bool CCharacterAudioManager::SActiveSound::IsPlaying() const {
  return mHandle && mHandle.IsActiveAndNotStopping();
}
