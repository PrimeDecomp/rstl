#include "Kyoto/Audio/CAudioSampleDescription.hpp"

#if RSTL_RETAIL_CORRUPTION
#include "Kyoto/Audio/CAudioManager.hpp"
#endif
#include "Kyoto/IObjectStore.hpp"
#include "Kyoto/SObjectTag.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

static CVector2f sDistanceRolloffProfiles[3][5] = {
    {CVector2f(0.f, 1.f), CVector2f(0.9f, 0.97f), CVector2f(0.95f, 0.95f), CVector2f(0.97f, 0.9f),
     CVector2f(1.f, 0.f)},
    {CVector2f(0.f, 1.f), CVector2f(0.3f, 0.7f), CVector2f(0.5f, 0.5f), CVector2f(0.7f, 0.3f),
     CVector2f(1.f, 0.f)},
    {CVector2f(0.f, 1.f), CVector2f(0.03f, 0.1f), CVector2f(0.05f, 0.05f), CVector2f(0.1f, 0.03f),
     CVector2f(1.f, 0.f)}};

#if RSTL_RETAIL_CORRUPTION
CAudioSampleDescription::CAudioSampleDescription(CInputStream& in, IObjectStore& pool, int version)
#else
CAudioSampleDescription::CAudioSampleDescription(CInputStream& in, IObjectStore& pool)
#endif
: mSample(pool.GetObj(SObjectTag('CSMP', CAssetId(in))))
, mRolloff(in.ReadFloat())
, mMaximumVoices(in.ReadInt32())
, x14_(in.ReadInt32())
, mMinimumDistance(in.ReadFloat())
, mMaximumDistance(in.ReadFloat())
, mVolume(in.ReadFloat())
, mFadeOutMilliseconds(in.ReadInt32())
, mPitch(in.ReadInt32())
, mPitchVariation(in.ReadInt32())
, mPitchBendRange(in.ReadInt32())
, mProbability(in.ReadFloat())
#if RSTL_RETAIL_CORRUPTION
, mStartDelay(version >= 5 ? in.ReadFloat() : 0.f)
, mStartDelayVariation(version >= 5 ? in.ReadFloat() : 0.f)
#endif
, mUseVelocity(in.ReadBool())
, x38_1_(in.ReadBool())
, x38_2_(in.ReadBool())
, x38_3_(in.ReadBool())
, x38_4_(in.ReadBool())
, mUseReverb(in.ReadBool())
, mActiveVoiceCount(0)
, mVolumeCurve(in)
, mPitchCurve(in)
, mPanCurve(in)
, mSurroundPanCurve(in)
, mTriggers(in)
#if RSTL_RETAIL_CORRUPTION
, mPriority(version >= 3 ? in.ReadInt32() : 127)
, mDopplerLevel(version >= 4 ? in.ReadFloat() : 1.f)
, mStealVoice(version >= 5 ? in.ReadBool() : true)
, mSpeaker(version >= 6 ? in.ReadBool() : false)
, mLowPassCurve(version >= 7 ? CMayaSpline(in) : CMayaSpline())
#endif
{
#if RSTL_RETAIL_CORRUPTION
  mLowPassCurve.SetClamp(CMayaSpline::kCM_Clamp, 0.f, 32000.f);
#endif
}

CAudioSampleHandle CAudioSampleDescription::CreatePannedChannel(float volume, float pan) const {
  if (mMaximumVoices != 0 && mActiveVoiceCount >= mMaximumVoices) {
#if RSTL_RETAIL_CORRUPTION
    if (mStealVoice) {
      CAudioManager::StopOldestChild(*this);
    } else {
      return CAudioSampleHandle(nullptr);
    }
#else
    return CAudioSampleHandle(nullptr);
#endif
  }
  if (IsSampleLoaded()) {
#if RSTL_RETAIL_CORRUPTION
    CAudioSampleHandle channel = mSample->PlaySound(
        CAudioSample::kPS_Paused, mSpeaker ? CAudioSample::kSS_Speaker : CAudioSample::kSS_Default,
        NAudioManager::kVG_Default, CAudioSample::kLM_Default);
#else
    CAudioSampleHandle channel = mSample->CreatePannedChannel(true);
#endif
    channel.SetVolume(volume * (mVolume * EvaluateVolumeCurve(0.f)));
    channel.SetSpeakerMixCoordinates(pan + EvaluatePanCurve(0.f),
                                     EvaluateSpeakerMixSecondAxisCurve(0.f));
#if RSTL_RETAIL_CORRUPTION
    channel.SetPriority(mPriority);
#endif
    return channel;
  }
  return CAudioSampleHandle(nullptr);
}

CAudioSampleHandle CAudioSampleDescription::CreateSpatialChannel(const CVector3f& position,
                                                            float volume) const {
  if (mMaximumVoices != 0 && mActiveVoiceCount >= mMaximumVoices) {
#if RSTL_RETAIL_CORRUPTION
    if (mStealVoice) {
      CAudioManager::StopOldestChild(*this);
    } else {
      return CAudioSampleHandle(nullptr);
    }
#else
    return CAudioSampleHandle(nullptr);
#endif
  }
  if (IsSampleLoaded()) {
#if RSTL_RETAIL_CORRUPTION
    CAudioSampleHandle channel = mSample->PlaySpatial(
        position, mMinimumDistance, mMaximumDistance, CAudioSample::kPS_Paused,
        NAudioManager::kVG_Default);
#else
    CAudioSampleHandle channel =
        mSample->CreateSpatialChannel(position, mMinimumDistance, mMaximumDistance, true);
#endif
    TRolloffPoints points =
        BuildDistanceRolloffPoints(mMinimumDistance, mMaximumDistance);
    channel.SetVolume(volume * (mVolume * EvaluateVolumeCurve(0.f)));
#if RSTL_RETAIL_CORRUPTION
    channel.SetPriority(mPriority);
    channel.SetDopplerLevel(mUseVelocity ? mDopplerLevel : 0.f);
#endif
    return channel;
  }
  return CAudioSampleHandle(nullptr);
}

bool CAudioSampleDescription::IsSampleLoaded() const { return mSample.IsLoaded(); }

float CAudioSampleDescription::EvaluateVolumeCurve(float time) const {
  if (mVolumeCurve.GetKnotCount() == 0) {
    return 1.f;
  }
  return mVolumeCurve.EvaluateAt(time);
}

float CAudioSampleDescription::EvaluatePitchCurve(float time) const {
  return mPitchCurve.EvaluateAt(time);
}

float CAudioSampleDescription::EvaluatePanCurve(float time) const {
  return mPanCurve.EvaluateAt(time);
}

float CAudioSampleDescription::EvaluateSpeakerMixSecondAxisCurve(float time) const {
  return mSurroundPanCurve.EvaluateAt(time);
}

bool CAudioSampleDescription::UsesPositionAndVelocity() const { return mUseVelocity; }

float CAudioSampleDescription::GetMinimumDistance() const { return mMinimumDistance; }

float CAudioSampleDescription::GetMaximumDistance() const { return mMaximumDistance; }

void CAudioSampleDescription::IncrementActiveVoiceCount() { ++mActiveVoiceCount; }

void CAudioSampleDescription::DecrementActiveVoiceCount() { --mActiveVoiceCount; }

float CAudioSampleDescription::GetFadeOutSeconds() const { return mFadeOutMilliseconds / 1000.f; }

CAudioSampleDescription::TRolloffPoints
CAudioSampleDescription::BuildDistanceRolloffPoints(float minimum, float maximum) const {
#if RSTL_RETAIL_CORRUPTION
  return BuildDistanceRolloffPoints(minimum, maximum, mRolloff);
}

CAudioSampleDescription::TRolloffPoints
CAudioSampleDescription::BuildDistanceRolloffPoints(float minimum, float maximum, float rolloff) {
#else
  const float& rolloff = mRolloff;
#endif
  const CVector2f* lower =
      rolloff < 0.f ? sDistanceRolloffProfiles[0] : sDistanceRolloffProfiles[1];
  const CVector2f* upper =
      rolloff < 0.f ? sDistanceRolloffProfiles[1] : sDistanceRolloffProfiles[2];
  const float factor = rolloff < 0.f ? 1.f + rolloff : rolloff;
  const float distanceRange = maximum - minimum;
  TRolloffPoints points;
  for (int i = 0; i < 5; ++i) {
    const CVector2f& upperPoint = upper[i];
    const CVector2f& point = CVector2f::Lerp(lower[i], upperPoint, factor);
    const float gain = point.GetY();
#if RSTL_RETAIL_CORRUPTION
    const FMOD_VECTOR position = {distanceRange * point.GetX() + minimum, gain, 0.f};
    points.push_back(position);
#else
    points.push_back(CVector3f(distanceRange * point.GetX() + minimum, gain, 0.f));
#endif
  }
  return points;
}

#if RSTL_RETAIL_CORRUPTION
bool CAudioSampleDescription::UsesReverb() const { return mUseReverb; }

float CAudioSampleDescription::GetStartDelay() const { return mStartDelay; }

float CAudioSampleDescription::GetStartDelayVariation() const { return mStartDelayVariation; }

bool CAudioSampleDescription::HasLowPassCurve() const { return mLowPassCurve.GetKnotCount() != 0; }

int CAudioSampleDescription::EvaluateLowPassCurve(float time) const {
  return mLowPassCurve.EvaluateAt(time);
}
#endif
