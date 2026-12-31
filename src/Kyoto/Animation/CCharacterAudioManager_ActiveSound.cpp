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
#if RSTL_RETAIL_CORRUPTION
, x28_(poi.GetUnk2C())
#endif
, mAreaId(areaId)
, mPriority(-3.402823466e38f)
#if RSTL_RETAIL_CORRUPTION
, x34_(0.f)
#endif
, mExclusive(false)
#if RSTL_RETAIL_CORRUPTION
, x38_1(false)
, x38_2((poi.GetFlags() & 0x20000000) != 0)
#endif
{
  const int flags = poi.GetFlags();
  const CTransform4f transform =
      worldTransform * animData.GetLocatorTransform(mLocator, true, nullptr);
  if ((flags & 0x40000000) > 0) {
#if RSTL_RETAIL_CORRUPTION
    mHandle = sound->PlaySound(areaId, 1.f, 0.f);
#else
    mHandle = sound->PlayPanned(areaId, 1.f, 0.f);
#endif
  } else {
#if RSTL_RETAIL_CORRUPTION
    mHandle = sound->PlaySound(areaId, transform.GetTranslation(), 1.f);
#else
    mHandle = sound->PlaySpatial(areaId, transform.GetTranslation(), 1.f);
#endif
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
#if RSTL_RETAIL_CORRUPTION
  mHandle.SetTranslation(transform.GetTranslation());
#else
  mHandle.SetPosition(transform.GetTranslation());
#endif
}

void CCharacterAudioManager::SActiveSound::Stop() {
#if RSTL_RETAIL_CORRUPTION
  mHandle.Stop();
#else
  mHandle.StopWithFade();
#endif
}

bool CCharacterAudioManager::SActiveSound::IsPlaying() const {
#if RSTL_RETAIL_CORRUPTION
  return mHandle && mHandle.IsPlaying();
#else
  return mHandle && mHandle.IsActiveAndNotStopping();
#endif
}
