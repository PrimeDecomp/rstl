#include "Kyoto/Audio/CAudioHandle.hpp"

#include "Kyoto/Audio/CAudioManager.hpp"
#include "Kyoto/Audio/CAudioVoice.hpp"
#include "Kyoto/Math/CVector3f.hpp"

uint CAudioHandle::mRefCount = 1;

CAudioHandle::CAudioHandle() : mID(0) {
#if RSTL_RETAIL_CORRUPTION
  mStopOnDestruction = false;
#endif
}

CAudioHandle::CAudioHandle(int voiceIndex) {
#if RSTL_RETAIL_CORRUPTION
  mStopOnDestruction = false;
#endif
  ++mRefCount;
  if ((mRefCount & 0x7f) == 0) {
    mRefCount = 1;
  }
  mID = (mRefCount << 8) | (voiceIndex & 0x7f);
}

#if RSTL_RETAIL_CORRUPTION
CAudioHandle::CAudioHandle(const CAudioHandle& other)
: mID(other.GetId()), mStopOnDestruction(other.mStopOnDestruction) {
  other.mStopOnDestruction = false;
}

CAudioHandle& CAudioHandle::operator=(const CAudioHandle& other) {
  if (mStopOnDestruction && mID != 0) {
    Stop();
  }
  mID = other.GetId();
  mStopOnDestruction = other.mStopOnDestruction;
  other.mStopOnDestruction = false;
  return *this;
}

CAudioHandle::~CAudioHandle() {
  if (mStopOnDestruction && mID != 0) {
    Stop();
  }
}

void CAudioHandle::SetNull() {
  if (mStopOnDestruction && mID != 0) {
    Stop();
  }
  mID = 0;
  mStopOnDestruction = false;
}
#endif

int CAudioHandle::GetVoiceIndex() const { return mID & 0x7f; }

#if RSTL_RETAIL_CORRUPTION
uint CAudioHandle::GetId() const { return mID; }

void CAudioHandle::Stop()
#else
void CAudioHandle::StopWithFade()
#endif
{
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->StopWithFade();
  }
}

#if RSTL_RETAIL_CORRUPTION
bool CAudioHandle::IsPlaying() const
#else
bool CAudioHandle::IsActiveAndNotStopping() const
#endif
{
  CAudioVoice* voice = CAudioManager::FindVoiceForHandle(*this);
  if (voice != nullptr) {
    return voice->HasAllocatedHandle() && !voice->IsStopping();
  }
  return false;
}

#if RSTL_RETAIL_CORRUPTION
void CAudioHandle::SetTranslation(const CVector3f& position) {
  SetTranslationAndVelocity(position, CVector3f::Zero());
}

void CAudioHandle::SetTranslationAndVelocity(const CVector3f& position, const CVector3f& velocity) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetPositionAndVelocity(position, velocity);
  }
}

void CAudioHandle::SetTranslationAndFrameDelta(const CVector3f& position, const CVector3f& delta,
                                               float dt) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetPositionAndVelocity(position, (1.f / dt) * delta);
  }
}
#else
void CAudioHandle::SetPosition(const CVector3f& position) {
  SetPositionAndVelocity(position, CVector3f::Zero());
}

void CAudioHandle::SetPositionAndScaledVelocity(const CVector3f& position,
                                                const CVector3f& velocity, float scale) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetPositionAndVelocity(position, scale * velocity);
  }
}

void CAudioHandle::SetPositionAndVelocity(const CVector3f& position, const CVector3f& velocity) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetPositionAndVelocity(position, velocity);
  }
}
#endif

void CAudioHandle::SetPan(float pan) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetPan(pan);
  }
}

void CAudioHandle::SetSurroundPan(float pan) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetSpeakerMixSecondAxis(pan);
  }
}

void CAudioHandle::SetVolume(float volume) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetVolume(volume);
  }
}

void CAudioHandle::SetPitchBend(float pitch) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetPitchBend(pitch);
  }
}

#if RSTL_RETAIL_CORRUPTION
void CAudioHandle::SetMuted(bool muted) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetHandleMuted(muted);
  }
}
#endif

#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
void CAudioHandle::SetPaused(bool paused) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetHandlePaused(paused);
  }
}
#endif

float CAudioHandle::GetElapsedSeconds() const {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    return voice->GetElapsedSeconds();
  }
  return 0.f;
}

void CAudioHandle::SetMinimumMaximumDistance(float minimum, float maximum) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetMinimumMaximumDistance(minimum, maximum);
  }
}

bool CAudioHandle::IsLooping() const {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    return voice->IsLooping();
  }
  return false;
}

#if RSTL_RETAIL_CORRUPTION
const CVector3f& CAudioHandle::GetTranslation() const {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    return voice->GetPosition();
  }
  return CVector3f::Zero();
}
#endif

bool CAudioHandle::IsExclusiveCharacterSound() const {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    return voice->IsExclusiveCharacterSound();
  }
  return false;
}

float CAudioHandle::GetCharacterSoundPriority() const {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    return voice->GetCharacterSoundPriority();
  }
  return 0.f;
}

#if RSTL_RETAIL_CORRUPTION
void CAudioHandle::SetLowPassFrequency(int frequency) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetLowPassFrequency(frequency);
  }
}

void CAudioHandle::SetChannelGroup(int group) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetChannelGroup(group);
  }
}

void CAudioHandle::SetAreaId(int areaId) {
  CAudioVoice* voice = CAudioManager::LookupVoice(*this);
  if (voice != nullptr) {
    voice->SetAreaId(areaId);
  }
}
#endif
