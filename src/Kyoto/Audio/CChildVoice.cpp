#include "Kyoto/Audio/CAudioVoice.hpp"

#include "Kyoto/Audio/CAudioManager.hpp"
#include "Kyoto/CRandom16.hpp"
#include "Kyoto/Math/CloseEnough.hpp"
#include "math.h"

CAudioVoice::CChildVoice::CChildVoice(const CAudioChannel& channel,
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
, mSurroundPan(0.f)
, mPanned(panned)
, mPendingUnpause(true)
, mPaused(false)
, mStopping(false) {
  CRandom16& random = CAudioManager::GetRandom();
  mPitch = random.Range(description.GetPitch() - description.GetPitchVariation(),
                        description.GetPitch() + description.GetPitchVariation());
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
  float fade = 1.f;
  if (mStopping) {
    mFadeElapsed += dt;
    fade = 1.f - mFadeElapsed / mDescription.GetFadeOutSeconds();
  }
  if (fade <= 0.f) {
    Stop();
  } else {
    const float volume = CMath::Clamp(
        0.f,
        fade * (mVolume * (mDescription.EvaluateVolumeCurve(mElapsed) * mDescription.GetVolume())),
        1.f);
    mChannel.SetVolume(volume);
    const int frequency =
        CalculatePlaybackFrequency(mPitchBend + mDescription.EvaluatePitchCurve(mElapsed));
    mChannel.SetPlaybackFrequency(frequency);
  }
  if (mPendingUnpause) {
    mChannel.SetPaused(false);
    mPendingUnpause = false;
  }
  mElapsed += dt;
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
  mRolloffPoints = mDescription.BuildDistanceRolloffPoints(minimum, maximum);
  mChannel.SetDistanceRolloffPoints(reinterpret_cast< FMOD_VECTOR* >(mRolloffPoints.data()),
                                    mRolloffPoints.size());
}

float CAudioVoice::CChildVoice::GetAudibility() const { return mChannel.GetAudibility(); }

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
