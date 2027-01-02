#include "Kyoto/Audio/CAudioVoice.hpp"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Audio/CAudioManager.hpp"
#include "Kyoto/CRandom16.hpp"

CAudioVoice::CAudioVoice()
: mSound()
, mHandle()
, mElapsed(-1.f)
, mVolume(-1.f)
, mPitchBend(-1.f)
, mPan(-1.f)
, mSurroundPan(-1.f)
, mMinimumDistance(-1.f)
, mMaximumDistance(-1.f)
#if RSTL_RETAIL_CORRUPTION
, mPlaybackVolume(1.f)
#endif
, mPosition(CVector3f::Zero())
, mVelocity(CVector3f::Zero())
, mAreaId(-1)
#if RSTL_RETAIL_CORRUPTION
, mContextFrequency(32000)
, mLowPassFrequency(32000)
#endif
, mContext(-1)
#if RSTL_RETAIL_CORRUPTION
, mChannelGroup(0)
, x50_(0.f)
#endif
, mChildren()
#if RSTL_RETAIL_CORRUPTION
, mSpatial(false)
, mPaused(false)
#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
, mHandlePaused(false)
#endif
, mMuted(false)
, mHandleMuted(false)
#endif
, mStopping(false) {}

void CAudioVoice::SetHandle(const CAudioHandle& handle) { mHandle = handle; }

void CAudioVoice::PlaySpatial(const CToken& sound, const CVector3f& position, float volume,
#if RSTL_RETAIL_CORRUPTION
                              int areaId, int context)
#else
                              int areaId)
#endif
{
  mPosition = position;
  mVelocity = CVector3f::Zero();
#if RSTL_RETAIL_CORRUPTION
  Play(sound, volume, 0.f, areaId, context, true);
#else
  Play(sound, volume, 0.f, areaId, true);
#endif
}

void CAudioVoice::Play(const CToken& sound, float volume, float pan, int areaId,
#if RSTL_RETAIL_CORRUPTION
                       int context,
#endif
                       bool spatial) {
  if (mSound) {
    mSound.clear();
  }
  mChildren.clear();
  mSound = rstl::optional_object< TLockedToken< CAudioSoundEffect > >(
      TLockedToken< CAudioSoundEffect >(sound));
  mSpatial = spatial;
  mVolume = volume;
  mPan = pan;
  mAreaId = areaId;
#if RSTL_RETAIL_CORRUPTION
  mPlaybackVolume = UsesPlaybackSettings() ? CAudioManager::GetPlaybackVolume() : 1.f;
  mContext = context == -1 ? CAudioManager::GetVoiceContext() : context;
  mChannelGroup = 0;
#else
  mContext = CAudioManager::GetVoiceContext();
#endif
  mPaused = false;
#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
  mHandlePaused = false;
#endif
#if RSTL_RETAIL_CORRUPTION
  mMuted = false;
  mHandleMuted = false;
#endif
  mStopping = false;
  mElapsed = 0.f;
  mPitchBend = 0.f;
  mSurroundPan = 0.f;
  mMinimumDistance = -1.f;
  mMaximumDistance = -1.f;
  x50_ = 0.f;
#if RSTL_RETAIL_CORRUPTION
  mContextFrequency = CAudioManager::HasContextFilter() && mContext == 1 && UsesPlaybackSettings()
             ? CAudioManager::GetContextFrequency()
             : 32000;
  mLowPassFrequency = 32000;
#endif
#if RSTL_KYOTO_DEBUG_BUILD
  if (CAudioManager::GetDebugOption(1)) {
    RS_DEBUGGER_PRINT_ADDED("Playing Sound %s\n", GetSoundName().data());
  }
#endif
  if (mSound && (*mSound)->GetDuration() == 0.f) {
    rstl::vector< CAudioSampleDescription >& descriptions = (*mSound)->GetDescriptions();
    float totalWeight = 0.f;
    for (rstl::vector< CAudioSampleDescription >::iterator it = descriptions.begin();
         it != descriptions.end(); ++it) {
      const int descriptionIndex = rstl::distance(descriptions.begin(), it);
      if (descriptionIndex != (*mSound)->GetLastSelectedDescriptionIndex()) {
        totalWeight += it->GetProbability();
      }
    }
    float remainingWeight = totalWeight * CAudioManager::GetRandom().Float();
    int selected = 0;
    for (rstl::vector< CAudioSampleDescription >::iterator it = descriptions.begin();
         it != descriptions.end(); ++it) {
      const int descriptionIndex = rstl::distance(descriptions.begin(), it);
      if (descriptionIndex != (*mSound)->GetLastSelectedDescriptionIndex()) {
        const CAudioSampleDescription& description = *it;
        remainingWeight -= description.GetProbability();
        if (remainingWeight <= 0.f) {
          selected = rstl::distance(descriptions.begin(), it);
          break;
        }
      }
    }
    if (descriptions.size() > 2) {
      (*mSound)->SetLastSelectedDescriptionIndex(selected);
    }
    if (mSpatial) {
      CAudioSampleHandle channel = descriptions[selected].CreateSpatialChannel(mPosition, GetChildVolume());
      if (channel) {
        mChildren.push_back(CChildVoice(channel, descriptions[selected], false, 0.f));
        mChildren.back().SetVolume(GetChildVolume());
#if RSTL_RETAIL_CORRUPTION
        mChildren.back().SetChannelGroup(mChannelGroup);
#endif
        mChildren.back().SetPitchBend(mPitchBend);
#if RSTL_RETAIL_CORRUPTION
        mChildren.back().SetMuted(IsEffectivelyMuted());
        ApplyReverb(descriptions[selected], 1.f);
#endif
      }
    } else {
      CAudioSampleHandle channel = descriptions[selected].CreatePannedChannel(GetChildVolume(), mPan);
      if (channel) {
        mChildren.push_back(CChildVoice(channel, descriptions[selected], true, 0.f));
        mChildren.back().SetVolume(GetChildVolume());
#if RSTL_RETAIL_CORRUPTION
        mChildren.back().SetChannelGroup(mChannelGroup);
#endif
        mChildren.back().SetPitchBend(mPitchBend);
#if RSTL_RETAIL_CORRUPTION
        mChildren.back().SetMuted(IsEffectivelyMuted());
#endif
        mChildren.back().SetSpeakerMixSecondAxis(mSurroundPan);
        mChildren.back().SetPan(mPan);
#if RSTL_RETAIL_CORRUPTION
        ApplyReverb(descriptions[selected], 1.f);
#endif
      }
    }
#if RSTL_RETAIL_CORRUPTION
    UpdateLowPassFrequency();
#endif
  }
}

void CAudioVoice::ReleaseSound() {
  mSound.clear();
#if RSTL_RETAIL_CORRUPTION
  mHandle.SetNull();
#else
  mHandle.Clear();
#endif
}

#if RSTL_RETAIL_CORRUPTION
const CAudioHandle&
#else
CAudioHandle
#endif
CAudioVoice::GetHandle() const { return mHandle; }

bool CAudioVoice::HasAllocatedHandle() const { return mSound && mHandle; }

void CAudioVoice::Update(float dt) {
  if (!mSound) {
    return;
  }
  if (!mHandle) {
    mSound.clear();
    return;
  }
  if (!IsPaused()) {
    const float previousElapsed = mElapsed;
    mElapsed += dt;
    if (mSound && mElapsed <= (*mSound)->GetDuration() && !mStopping) {
      rstl::vector< CAudioSampleDescription >& descriptions = (*mSound)->GetDescriptions();
      for (rstl::vector< CAudioSampleDescription >::iterator it = descriptions.begin();
           it != descriptions.end(); ++it) {
        const rstl::vector< rstl::pair< float, float > >& triggers = it->GetTriggers();
        for (rstl::vector< rstl::pair< float, float > >::const_iterator trigger = triggers.begin();
             trigger != triggers.end(); ++trigger) {
          if (trigger->first >= mElapsed) {
            break;
          }
          if (trigger->first >= previousElapsed) {
            CRandom16& random = CAudioManager::GetRandom();
            if (random.Float() <= it->GetProbability()) {
              if (mSpatial) {
                CAudioSampleHandle channel = it->CreateSpatialChannel(mPosition, GetChildVolume());
                if (channel) {
#if RSTL_RETAIL_CORRUPTION
                  mChildren.push_back(CChildVoice(channel, *it, false, trigger->second));
#else
                  mChildren.push_back(CChildVoice(channel, *it, false, 0.f));
#endif
                  mChildren.back().SetVolume(GetChildVolume());
#if RSTL_RETAIL_CORRUPTION
                  mChildren.back().SetChannelGroup(mChannelGroup);
#endif
                  mChildren.back().SetPitchBend(mPitchBend);
#if RSTL_RETAIL_CORRUPTION
                  mChildren.back().SetMuted(IsEffectivelyMuted());
                  ApplyReverb(*it, 1.f);
                  UpdateLowPassFrequency();
                  if (mMinimumDistance != -1.f && mMaximumDistance != -1.f) {
                    mChildren.back().SetMinimumMaximumDistance(mMinimumDistance, mMaximumDistance);
                  }
#endif
                }
              } else {
                CAudioSampleHandle channel = it->CreatePannedChannel(GetChildVolume(), mPan);
                if (channel) {
#if RSTL_RETAIL_CORRUPTION
                  mChildren.push_back(CChildVoice(channel, *it, true, trigger->second));
#else
                  mChildren.push_back(CChildVoice(channel, *it, true, 0.f));
#endif
                  mChildren.back().SetVolume(GetChildVolume());
#if RSTL_RETAIL_CORRUPTION
                  mChildren.back().SetChannelGroup(mChannelGroup);
#endif
                  mChildren.back().SetPitchBend(mPitchBend);
#if RSTL_RETAIL_CORRUPTION
                  mChildren.back().SetMuted(IsEffectivelyMuted());
#endif
                  mChildren.back().SetSpeakerMixSecondAxis(mSurroundPan);
                  mChildren.back().SetPan(mPan);
#if RSTL_RETAIL_CORRUPTION
                  ApplyReverb(*it, 1.f);
                  UpdateLowPassFrequency();
#endif
#if !RSTL_RETAIL_CORRUPTION
                  if (mMinimumDistance != -1.f && mMaximumDistance != -1.f) {
                    mChildren.back().SetMinimumMaximumDistance(mMinimumDistance, mMaximumDistance);
                  }
#endif
                }
              }
            }
          }
        }
      }
    }
#if RSTL_RETAIL_CORRUPTION
    float scale = 1.f;
    const rstl::vector< int >& indices = (*mSound)->GetVolumeIndices();
    for (rstl::vector< int >::const_iterator index = indices.begin(); index != indices.end(); ++index) {
      scale = CMath::Min(CAudioManager::GetVolumeScale(*index), scale);
    }
#endif
    rstl::list< CChildVoice >::iterator it = mChildren.begin();
    const rstl::list< CChildVoice >::iterator end = mChildren.end();
    for (; it != end;) {
      if (it->IsPlaying()) {
#if RSTL_RETAIL_CORRUPTION
        it->SetVolumeScale(scale);
#endif
        it->Update(dt, mElapsed);
        ++it;
      } else {
        it = mChildren.erase(it);
      }
    }
  }
  if (mSound && mElapsed > 15.f + (*mSound)->GetDuration() && !IsLooping()) {
    StopWithFade();
  }
  if (mSound && mElapsed > (*mSound)->GetDuration() && mChildren.empty()) {
    ReleaseSound();
  }
}

void CAudioVoice::StopWithFade() {
  mStopping = true;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->StopWithFade();
  }
}

void CAudioVoice::SetVolume(float volume) {
  mVolume = volume;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
#if RSTL_RETAIL_CORRUPTION
    it->SetVolume(volume * mPlaybackVolume);
#else
    it->SetVolume(volume);
#endif
  }
}

void CAudioVoice::SetPan(float pan) {
  mPan = pan;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->SetPan(pan);
  }
}

void CAudioVoice::SetPitchBend(float pitch) {
  mPitchBend = pitch;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->SetPitchBend(pitch);
  }
}

void CAudioVoice::SetSpeakerMixSecondAxis(float pan) {
  mSurroundPan = pan;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->SetSpeakerMixSecondAxis(pan);
  }
}

void CAudioVoice::SetPositionAndVelocity(const CVector3f& position, const CVector3f& velocity) {
  mPosition = position;
  mVelocity = velocity;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->SetPositionAndVelocity(position, velocity);
  }
}

float CAudioVoice::GetElapsedSeconds() const { return mElapsed; }

bool CAudioVoice::IsLooping() const { return mSound ? (*mSound)->IsLooping() : false; }

bool CAudioVoice::IsExclusiveCharacterSound() const {
  return mSound ? (*mSound)->IsExclusiveCharacterSound() : false;
}

float CAudioVoice::GetCharacterSoundPriority() const {
  return mSound ? (*mSound)->GetCharacterSoundPriority() : 0.f;
}

#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
void CAudioVoice::SetHandlePaused(bool paused) {
  mHandlePaused = paused;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->SetPaused(IsPaused());
  }
}
#endif

void CAudioVoice::SetPaused(bool paused) {
  mPaused = paused;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
    it->SetPaused(IsPaused());
#else
    it->SetPaused(paused);
#endif
  }
}

bool CAudioVoice::IsSpatial() const { return mSpatial; }

const CVector3f& CAudioVoice::GetPosition() const { return mPosition; }

void CAudioVoice::SetMinimumMaximumDistance(float minimum, float maximum) {
  if (mSpatial) {
    mMinimumDistance = minimum;
    mMaximumDistance = maximum;
    for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
      it->SetMinimumMaximumDistance(minimum, maximum);
    }
  }
}

rstl::string CAudioVoice::GetSoundName() {
  if (mSound) {
    return (*mSound)->GetName();
  }
  return rstl::string_l("unknown");
}

#if RSTL_KYOTO_DEBUG_BUILD
float CAudioVoice::GetMaximumChildAudibility() {
  float audibility = 0.f;
  for (rstl::list< CChildVoice >::const_iterator it = mChildren.begin(); it != mChildren.end();
       ++it) {
    audibility = CMath::Max(it->GetAudibility(), audibility);
  }
  return audibility;
}
#endif

rstl::pair< float, float > CAudioVoice::GetMinimumMaximumDistance() {
  float minimum = mMinimumDistance;
  if (minimum < 0.f) {
    minimum = 1000.f;
    for (rstl::list< CChildVoice >::const_iterator it = mChildren.begin(); it != mChildren.end();
         ++it) {
      minimum = CMath::Min(it->GetSampleDescription().GetMinimumDistance(), minimum);
    }
  }
  float maximum = mMaximumDistance;
  if (maximum < 0.f) {
    for (rstl::list< CChildVoice >::const_iterator it = mChildren.begin(); it != mChildren.end();
         ++it) {
      maximum = CMath::Max(it->GetSampleDescription().GetMaximumDistance(), maximum);
    }
  }
  return rstl::pair< float, float >(minimum, maximum);
}

int CAudioVoice::GetAreaId() const { return mAreaId; }

#if RSTL_RETAIL_CORRUPTION
void CAudioVoice::SetHandleMuted(bool muted) {
  mHandleMuted = muted;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->SetMuted(IsEffectivelyMuted());
  }
}
#endif

bool CAudioVoice::IsMuted() const { return mMuted; }

void CAudioVoice::SetMuted(bool muted) {
  mMuted = muted;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
#if RSTL_RETAIL_CORRUPTION
    it->SetMuted(IsEffectivelyMuted());
#else
    it->SetMuted(muted);
#endif
  }
}

int CAudioVoice::GetContext() const { return mContext; }

bool CAudioVoice::IsStopping() const { return mStopping; }

#if RSTL_RETAIL_CORRUPTION
rstl::list< CAudioVoice::CChildVoice >& CAudioVoice::GetChildren() { return mChildren; }

void CAudioVoice::ApplyReverb(const CAudioSampleDescription& description, float amount) {
  if (mAreaId != -1 && description.UsesReverb()) {
    mChildren.back().SetReverb(CAudioManager::GetReverbBus(mAreaId), amount);
  }
}

void CAudioVoice::SetAreaId(int areaId) {
  if (areaId == mAreaId) {
    return;
  }
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    ApplyReverb(it->GetSampleDescription(), 0.f);
  }
  mAreaId = areaId;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    ApplyReverb(it->GetSampleDescription(), 1.f);
  }
}

void CAudioVoice::SetContextFrequency(int frequency) {
  if (mContext == 1) {
    mContextFrequency = frequency;
    UpdateLowPassFrequency();
  }
}

void CAudioVoice::SetLowPassFrequency(int frequency) {
  mLowPassFrequency = frequency;
  UpdateLowPassFrequency();
}

void CAudioVoice::UpdateLowPassFrequency() {
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->SetLowPassFrequency(CMath::Min(mContextFrequency, mLowPassFrequency));
  }
}

bool CAudioVoice::UsesPlaybackSettings() const { return mSound && (*mSound)->UsesPlaybackSettings(); }

void CAudioVoice::SetChannelGroup(int group) {
  mChannelGroup = group;
  for (rstl::list< CChildVoice >::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
    it->SetChannelGroup(group);
  }
}
#endif
