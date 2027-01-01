#include "Kyoto/Audio/CAudioVoice.hpp"

#include "Kyoto/Audio/CAudioManager.hpp"
#include "Kyoto/CRandom16.hpp"
#include "Kyoto/Math/CloseEnough.hpp"
#include "math.h"

CAudioVoice::CChildVoice::CChildVoice(const CAudioSampleHandle& channel,
                                      CAudioSampleDescription& description, bool panned,
                                      float duration)
: mChannel(channel)
, mDescription(description)
, mRolloffPoints()
, mDuration(duration)
, mElapsed(0.f)
, mFadeElapsed(0.f)
, mVolume(1.f)
, mPitchBend(0.f)
, mPan(0.f)
#if RSTL_RETAIL_CORRUPTION
, mSurroundPan(1.f)
, mStartDelay(0.f)
, mMinimumDistance(0.f)
, mVolumeScale(1.f)
, mTimeSinceAttenuationUpdate(100.f)
, mStartGain(1.f)
, mTargetGain(1.f)
, mStartFrequency(32000)
, mTargetFrequency(32000)
, mBlendRemaining(0.f)
#else
, mSurroundPan(0.f)
#endif
, mPanned(panned)
, mPendingUnpause(true)
, mPaused(false)
, mStopping(false) {
  CRandom16& random = CAudioManager::GetRandom();
  mPitch = random.Range(description.GetPitch() - description.GetPitchVariation(),
                        description.GetPitch() + description.GetPitchVariation());
#if RSTL_RETAIL_CORRUPTION
  const float variation = description.GetStartDelayVariation();
  const float delay = random.Float() * variation;
  mStartDelay = description.GetStartDelay() + delay;
#endif
  mDescription.IncrementActiveVoiceCount();
  SetMinimumMaximumDistance(mDescription.GetMinimumDistance(), mDescription.GetMaximumDistance());
}

CAudioVoice::CChildVoice::CChildVoice(const CChildVoice& other)
: mChannel(other.mChannel)
, mDescription(other.mDescription)
, mRolloffPoints()
, mDuration(other.mDuration)
, mElapsed(other.mElapsed)
, mFadeElapsed(other.mFadeElapsed)
, mPitch(other.mPitch)
, mVolume(other.mVolume)
, mPitchBend(other.mPitchBend)
, mPan(other.mPan)
, mSurroundPan(other.mSurroundPan)
#if RSTL_RETAIL_CORRUPTION
, mStartDelay(other.mStartDelay)
, mTimeSinceAttenuationUpdate(other.mTimeSinceAttenuationUpdate)
, mStartGain(other.mStartGain)
, mTargetGain(other.mTargetGain)
, mStartFrequency(other.mStartFrequency)
, mTargetFrequency(other.mTargetFrequency)
, mBlendRemaining(other.mBlendRemaining)
#endif
, mPanned(other.mPanned)
, mPendingUnpause(other.mPendingUnpause)
, mPaused(other.mPaused)
, mStopping(other.mStopping) {
  mDescription.IncrementActiveVoiceCount();
  SetMinimumMaximumDistance(mDescription.GetMinimumDistance(), mDescription.GetMaximumDistance());
}

CAudioVoice::CChildVoice::~CChildVoice() {
  if (mChannel) {
    mDescription.DecrementActiveVoiceCount();
  }
}

int CAudioVoice::CChildVoice::CalculatePlaybackFrequency(float pitchBend) const {
  pitchBend = CMath::Clamp(-1.f, pitchBend, 1.f);
  const float factor = pow(2.0, (mPitch + pitchBend * mDescription.GetPitchBendRange()) / 1200.f);
  const int baseFrequency = mChannel.GetSampleBaseFrequency();
  return baseFrequency * factor;
}

void CAudioVoice::CChildVoice::Update(float dt, float voiceElapsed) {
  if (mPaused) {
    return;
  }
  if (mDuration != 0.f && mElapsed >= mDuration) {
    StopWithFade();
  }
  if (mPanned) {
    const float pan = mPan + mDescription.EvaluatePanCurve(mElapsed);
    const float surroundPan =
        mSurroundPan + mDescription.EvaluateSpeakerMixSecondAxisCurve(mElapsed);
    mChannel.SetSpeakerMixCoordinates(pan, surroundPan);
  }
#if RSTL_RETAIL_CORRUPTION
  else if (CAudioManager::mpFMODSystem != nullptr) {
    FMOD_VECTOR position, up;
    CAudioManager::mpFMODSystem->get3DListenerAttributes(0, &position, nullptr, nullptr, &up);
    const CVector3f listener(position.x, position.y, position.z);
    const CVector3f axis(up.x, up.y, up.z);
    const CVector3f delta = listener - mChannel.GetPosition();
    const CVector3f projected = delta - (0.95f * CVector3f::Dot(axis, delta)) * axis;
    const float radius = 2.f * mMinimumDistance;
    if (projected.MagSquared() < radius * radius) {
      const float ratio = projected.Magnitude() / radius;
      mChannel.SetPanLevel(ratio * ratio);
      mChannel.SetSpeakerMixCoordinates(0.f, 0.f);
    } else {
      mChannel.SetPanLevel(1.f);
    }
  }
#endif
  float fade = 1.f;
  if (mStopping) {
    mFadeElapsed += dt;
    fade = 1.f - mFadeElapsed / mDescription.GetFadeOutSeconds();
  }
  if (fade <= 0.f) {
    Stop();
  } else {
    float gain = fade * (mVolume * (mDescription.EvaluateVolumeCurve(mElapsed) * mDescription.GetVolume()));
#if RSTL_RETAIL_CORRUPTION
    gain = mVolumeScale * (mStartGain * gain);
#endif
    const float volume = CMath::Clamp(0.f, gain, 1.f);
    mChannel.SetVolume(volume);
    const int frequency =
        CalculatePlaybackFrequency(mPitchBend + mDescription.EvaluatePitchCurve(mElapsed));
    mChannel.SetPlaybackFrequency(frequency);
  }
#if RSTL_RETAIL_CORRUPTION
  const int limit = GetLowPassLimit();
  if (mBlendRemaining > 0.f) {
    mBlendRemaining = CMath::Max(0.f, mBlendRemaining - dt);
    mChannel.SetLowPassFrequency(CMath::Min(limit, GetAttenuationFrequency()));
  } else if (mDescription.HasLowPassCurve()) {
    mChannel.SetLowPassFrequency(limit);
  }
  if (mPendingUnpause) {
    mStartDelay -= dt;
    if (mStartDelay <= 0.f) {
      mChannel.SetPaused(false);
      mPendingUnpause = false;
    }
  }
  if (!mPendingUnpause) {
    mElapsed += dt;
    mTimeSinceAttenuationUpdate += dt;
  }
#else
  if (mPendingUnpause) {
    mChannel.SetPaused(false);
    mPendingUnpause = false;
  }
  mElapsed += dt;
#endif
}

void CAudioVoice::CChildVoice::StopWithFade() {
  if (!close_enough(0.f, mDescription.GetFadeOutSeconds())) {
    mStopping = true;
  } else {
    Stop();
  }
}

void CAudioVoice::CChildVoice::SetPitchBend(float pitch) {
  mPitchBend = CMath::Clamp(-1.f, pitch, 1.f);
}

void CAudioVoice::CChildVoice::SetVolume(float volume) {
  mVolume = volume;
  if (close_enough(volume, 0.f)) {
    mChannel.SetVolume(0.f);
  }
}

void CAudioVoice::CChildVoice::SetPan(float pan) { mPan = CMath::Clamp(-1.f, pan, 1.f); }

void CAudioVoice::CChildVoice::SetSpeakerMixSecondAxis(float pan) {
  mSurroundPan = CMath::Clamp(-1.f, pan, 1.f);
}

bool CAudioVoice::CChildVoice::IsPlaying() const { return mChannel.IsPlaying(); }

void CAudioVoice::CChildVoice::SetPositionAndVelocity(const CVector3f& position,
                                                      const CVector3f& velocity) {
  if (mDescription.UsesPositionAndVelocity()) {
    mChannel.SetPositionAndVelocity(position, velocity);
  } else {
    mChannel.SetPosition(position);
  }
}

void CAudioVoice::CChildVoice::SetPaused(bool paused) {
  mPaused = paused;
  mChannel.SetPaused(paused);
}

void CAudioVoice::CChildVoice::SetMinimumMaximumDistance(float minimum, float maximum) {
#if RSTL_RETAIL_CORRUPTION
  mMinimumDistance = minimum;
#endif
  mRolloffPoints = mDescription.BuildDistanceRolloffPoints(minimum, maximum);
#if RSTL_RETAIL_CORRUPTION
  mChannel.SetDistanceRolloffPoints(mRolloffPoints.data(), mRolloffPoints.size());
#else
  mChannel.SetDistanceRolloffPoints(reinterpret_cast< FMOD_VECTOR* >(mRolloffPoints.data()),
                                    mRolloffPoints.size());
#endif
}

#if RSTL_KYOTO_DEBUG_BUILD
float CAudioVoice::CChildVoice::GetAudibility() const { return mChannel.GetAudibility(); }
#endif

#if RSTL_RETAIL_CORRUPTION
float CAudioVoice::CChildVoice::GetElapsedSeconds() const { return mElapsed; }
#endif

const CAudioSampleDescription& CAudioVoice::CChildVoice::GetSampleDescription() const {
  return mDescription;
}

void CAudioVoice::CChildVoice::SetMuted(bool muted) { mChannel.SetMuted(muted); }

void CAudioVoice::CChildVoice::Stop() {
  if (mPendingUnpause) {
    mChannel.SetMuted(true);
    mChannel.SetPaused(false);
    mPendingUnpause = false;
  }
  mChannel.Stop();
  mDescription.DecrementActiveVoiceCount();
}

#if RSTL_RETAIL_CORRUPTION
bool CAudioVoice::CChildVoice::IsStopping() const { return mStopping; }

void CAudioVoice::CChildVoice::SetReverb(int bus, float amount) { mChannel.SetReverb(bus, amount); }

void CAudioVoice::CChildVoice::SetLowPassFrequency(int frequency) {
  mLowPassFrequency = frequency;
  const int limit = GetLowPassLimit();
  mChannel.SetLowPassFrequency(CMath::Min(limit, GetAttenuationFrequency()));
}

float CAudioVoice::CChildVoice::GetTimeSinceAttenuationUpdate() const {
  return mTimeSinceAttenuationUpdate;
}

void CAudioVoice::CChildVoice::SetAttenuation(int frequency, float gain) {
  if (mElapsed <= 0.06f) {
    mStartGain = mTargetGain = gain;
    mStartFrequency = mTargetFrequency = frequency;
    mBlendRemaining = 0.f;
  } else {
    mStartGain = GetAttenuationGain();
    mStartFrequency = GetAttenuationFrequency();
    mTargetGain = gain;
    mTargetFrequency = frequency;
    mBlendRemaining = 0.25f;
  }
  const int limit = GetLowPassLimit();
  mChannel.SetLowPassFrequency(CMath::Min(limit, GetAttenuationFrequency()));
  mTimeSinceAttenuationUpdate = 0.f;
}

void CAudioVoice::CChildVoice::SetVolumeScale(float scale) { mVolumeScale = scale; }

float CAudioVoice::CChildVoice::GetAttenuationGain() const {
  const float t = mBlendRemaining / 0.25f;
  return (1.f - t) * mTargetGain + t * mStartGain;
}

int CAudioVoice::CChildVoice::GetAttenuationFrequency() const {
  const float t = mBlendRemaining / 0.25f;
  return (1.f - t) * mTargetFrequency + t * mStartFrequency;
}

void CAudioVoice::CChildVoice::SetChannelGroup(int group) {
  mChannel.SetChannelGroup(CAudioManager::GetChannelGroup(group));
}
#endif
