#ifndef _CAUDIOSAMPLEDESCRIPTION
#define _CAUDIOSAMPLEDESCRIPTION

#include "Kyoto/Audio/CAudioSample.hpp"
#include "Kyoto/Math/CMayaSpline.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "Kyoto/TToken.hpp"
#include "rstl/static_assert.hpp"

class CAudioSampleDescription { // Guessed name
public:
#if RSTL_RETAIL_CORRUPTION
  CAudioSampleDescription(CInputStream& in, IObjectStore& pool, int version);
  typedef rstl::reserved_vector< FMOD_VECTOR, 5 > TRolloffPoints;
  // Guessed names
  static TRolloffPoints
  BuildDistanceRolloffPoints(float minimum, float maximum, float rolloff);
  bool UsesReverb() const;
  float GetStartDelay() const;
  float GetStartDelayVariation() const;
  bool HasLowPassCurve() const;
  int EvaluateLowPassCurve(float time) const;
#else
  typedef rstl::reserved_vector< CVector3f, 5 > TRolloffPoints;
  CAudioSampleDescription(CInputStream& in, IObjectStore& pool);
#endif
  ~CAudioSampleDescription() {}
  TRolloffPoints BuildDistanceRolloffPoints(float minimum, float maximum) const; // Guessed name
  float GetFadeOutSeconds() const;                                                   // Guessed name
  void DecrementActiveVoiceCount();                                                  // Guessed name
  void IncrementActiveVoiceCount();                                                  // Guessed name
  float GetMaximumDistance() const;                                                  // Guessed name
  float GetMinimumDistance() const;                                                  // Guessed name
  bool UsesPositionAndVelocity() const;                                              // Guessed name
  float EvaluateSpeakerMixSecondAxisCurve(float time) const;                         // Guessed name
  float EvaluatePanCurve(float time) const;                                          // Guessed name
  float EvaluatePitchCurve(float time) const;                                        // Guessed name
  float EvaluateVolumeCurve(float time) const;                                       // Guessed name
  bool IsSampleLoaded() const;                                                       // Guessed name
  CAudioSampleHandle CreateSpatialChannel(const CVector3f& position, float volume) const; // Guessed name
  CAudioSampleHandle CreatePannedChannel(float volume, float pan) const;                  // Guessed name
  float GetVolume() const { return mVolume; }                                        // Guessed name
  int GetPitch() const { return mPitch; }                                            // Guessed name
  int GetPitchVariation() const { return mPitchVariation; }                          // Guessed name
  int GetPitchBendRange() const { return mPitchBendRange; }                          // Guessed name
  float GetProbability() const { return mProbability; }                              // Guessed name
  // Guessed name
  const rstl::vector< rstl::pair< float, float > >& GetTriggers() const { return mTriggers; }

private:
  TLockedToken< CAudioSample > mSample;
  float mRolloff;
  int mMaximumVoices;
  int x14_;
  float mMinimumDistance;
  float mMaximumDistance;
  float mVolume;
  int mFadeOutMilliseconds;
  int mPitch;
  int mPitchVariation;
  int mPitchBendRange;
  float mProbability;
#if RSTL_RETAIL_CORRUPTION
  float mStartDelay;
  float mStartDelayVariation;
#endif
  uint mUseVelocity : 1;
  uint x38_1_ : 1;
  uint x38_2_ : 1;
  uint x38_3_ : 1;
  uint x38_4_ : 1;
  uint mUseReverb : 1;
  int mActiveVoiceCount;
  CMayaSpline mVolumeCurve;
  CMayaSpline mPitchCurve;
  CMayaSpline mPanCurve;
  CMayaSpline mSurroundPanCurve;
  rstl::vector< rstl::pair< float, float > > mTriggers;
#if RSTL_RETAIL_CORRUPTION
  int mPriority;
  float mDopplerLevel;
  uint mStealVoice : 1;
  uint mSpeaker : 1;
  CMayaSpline mLowPassCurve;
#endif
};
#if RSTL_RETAIL_CORRUPTION
CHECK_SIZEOF(CAudioSampleDescription, 0x1a0)
#else
CHECK_SIZEOF(CAudioSampleDescription, 0x160)
#endif

#endif // _CAUDIOSAMPLEDESCRIPTION
