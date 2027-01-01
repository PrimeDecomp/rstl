#ifndef _CAUDIOVOICE
#define _CAUDIOVOICE

#include "Kyoto/Audio/CAudioHandle.hpp"
#include "Kyoto/Audio/CAudioSoundEffect.hpp"
#include "rstl/list.hpp"
#include "rstl/optional_object.hpp"
#include "rstl/static_assert.hpp"

class CAudioVoice { // Guessed name
public:
  class CChildVoice { // Guessed name
  public:
    CChildVoice(const CAudioSampleHandle& channel, CAudioSampleDescription& description, bool panned,
                float duration);
    CChildVoice(const CChildVoice& other);
    ~CChildVoice();
    void Stop();                                                  // Guessed name
    void SetMuted(bool muted);                                    // Guessed name
    const CAudioSampleDescription& GetSampleDescription() const;  // Guessed name
#if RSTL_KYOTO_DEBUG_BUILD
    float GetAudibility() const;                                  // Guessed name
#endif
    void SetMinimumMaximumDistance(float minimum, float maximum); // Guessed name
    void SetPaused(bool paused);                                  // Guessed name
    void SetPositionAndVelocity(const CVector3f& position,
                                const CVector3f& velocity); // Guessed name
    bool IsPlaying() const;                                 // Guessed name
    void SetSpeakerMixSecondAxis(float pan);                // Guessed name
    void SetPan(float pan);                                 // Guessed name
    void SetVolume(float volume);                           // Guessed name
    void SetPitchBend(float pitch);                         // Guessed name
#if RSTL_RETAIL_CORRUPTION
    // Guessed names
    float GetElapsedSeconds() const;
    bool IsStopping() const;
    void SetReverb(int bus, float amount);
    void SetLowPassFrequency(int frequency);
    float GetTimeSinceAttenuationUpdate() const;
    void SetAttenuation(int frequency, float gain);
    void SetVolumeScale(float scale);
    float GetAttenuationGain() const;
    int GetAttenuationFrequency() const;
    void SetChannelGroup(int group);
#endif
    void StopWithFade();                                    // Guessed name
    void Update(float dt, float voiceElapsed);              // Guessed name
    int CalculatePlaybackFrequency(float pitchBend) const;  // Guessed name

  private:
#if RSTL_RETAIL_CORRUPTION
    int GetLowPassLimit() const { // Guessed name
      return mDescription.HasLowPassCurve()
                 ? CMath::Min(mDescription.EvaluateLowPassCurve(mElapsed), mLowPassFrequency)
                 : mLowPassFrequency;
    }
#endif
    CAudioSampleHandle mChannel;
    CAudioSampleDescription& mDescription;
    CAudioSampleDescription::TRolloffPoints mRolloffPoints;
    float mDuration;
    float mElapsed;
    float mFadeElapsed;
    int mPitch;
    float mVolume;
    float mPitchBend;
    float mPan;
    float mSurroundPan;
#if RSTL_RETAIL_CORRUPTION
    float mStartDelay;
    float mMinimumDistance;
    float mVolumeScale;
    float mTimeSinceAttenuationUpdate;
    float mStartGain;
    float mTargetGain;
    int mStartFrequency;
    int mTargetFrequency;
    float mBlendRemaining;
    int mLowPassFrequency;
#endif
    bool mPanned : 1;
    bool mPendingUnpause : 1;
    bool mPaused : 1;
    bool mStopping : 1;
  };

  CAudioVoice();
  bool IsStopping() const;                                                           // Guessed name
  int GetContext() const;                                                            // Guessed name
  void SetMuted(bool muted);                                                         // Guessed name
  bool IsMuted() const;                                                              // Guessed name
  int GetAreaId() const;                                                             // Guessed name
  rstl::pair< float, float > GetMinimumMaximumDistance();                            // Guessed name
#if RSTL_KYOTO_DEBUG_BUILD
  float GetMaximumChildAudibility();                                                 // Guessed name
#endif
  rstl::string GetSoundName();                                                       // Guessed name
  void SetMinimumMaximumDistance(float minimum, float maximum);                      // Guessed name
  const CVector3f& GetPosition() const;                                              // Guessed name
  bool IsSpatial() const;                                                            // Guessed name
  void SetPaused(bool paused);                                                       // Guessed name
  float GetCharacterSoundPriority() const;                                           // Guessed name
  bool IsExclusiveCharacterSound() const;                                            // Guessed name
  bool IsLooping() const;                                                            // Guessed name
  float GetElapsedSeconds() const;                                                   // Guessed name
  void SetPositionAndVelocity(const CVector3f& position, const CVector3f& velocity); // Guessed name
  void SetSpeakerMixSecondAxis(float pan);                                           // Guessed name
  void SetPitchBend(float pitch);                                                    // Guessed name
  void SetPan(float pan);                                                            // Guessed name
  void SetVolume(float volume);                                                      // Guessed name
  void StopWithFade();                                                               // Guessed name
  void Update(float dt);                                                             // Guessed name
  bool HasAllocatedHandle() const;                                                   // Guessed name
#if RSTL_RETAIL_CORRUPTION
#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
  void SetHandlePaused(bool paused); // Guessed name
#endif
  rstl::list< CChildVoice >& GetChildren(); // Guessed name
  void SetContextFrequency(int frequency); // Guessed name
  void SetHandleMuted(bool muted); // Guessed name
  void SetLowPassFrequency(int frequency); // Guessed name
  void SetChannelGroup(int group); // Guessed name
  void SetAreaId(int areaId); // Guessed name
  const CAudioHandle& GetHandle() const; // Guessed name
#else
  CAudioHandle GetHandle() const;                                                    // Guessed name
#endif
  void ReleaseSound();                                                               // Guessed name
#if RSTL_RETAIL_CORRUPTION
  // Guessed names
  void Play(const CToken& sound, float volume, float pan, int areaId, int context, bool spatial);
  void PlaySpatial(const CToken& sound, const CVector3f& position, float volume, int areaId,
                   int context);
#else
  void Play(const CToken& sound, float volume, float pan, int areaId, bool spatial); // Guessed name
  // Guessed name
  void PlaySpatial(const CToken& sound, const CVector3f& position, float volume, int areaId);
#endif
  void SetHandle(const CAudioHandle& handle); // Guessed name

private:
  float GetChildVolume() const { // Guessed name
#if RSTL_RETAIL_CORRUPTION
    return mVolume * mPlaybackVolume;
#else
    return mVolume;
#endif
  }

  bool IsPaused() const { // Guessed name
#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
    return mHandlePaused || mPaused;
#else
    return mPaused;
#endif
  }

#if RSTL_RETAIL_CORRUPTION
  bool UsesPlaybackSettings() const; // Guessed name
  void UpdateLowPassFrequency(); // Guessed name
  void ApplyReverb(const CAudioSampleDescription& description, float amount); // Guessed name
  bool IsEffectivelyMuted() const { return mMuted || mHandleMuted; } // Guessed name
#endif

  rstl::optional_object< TLockedToken< CAudioSoundEffect > > mSound;
  mutable CAudioHandle mHandle; // Guessed name
  float mElapsed;
  float mVolume;
  float mPitchBend;
  float mPan;
  float mSurroundPan;
  float mMinimumDistance;
  float mMaximumDistance;
#if RSTL_RETAIL_CORRUPTION
  float mPlaybackVolume;
#endif
  CVector3f mPosition;
  CVector3f mVelocity;
  int mAreaId;
#if RSTL_RETAIL_CORRUPTION
  int mContextFrequency;
  int mLowPassFrequency;
#endif
  int mContext;
#if RSTL_RETAIL_CORRUPTION
  int mChannelGroup;
#endif
  float x50_;
  rstl::list< CChildVoice > mChildren;
  bool mSpatial : 1;
  bool mPaused : 1;
#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
  bool mHandlePaused : 1; // Guessed name
#endif
  bool mMuted : 1;
#if RSTL_RETAIL_CORRUPTION
  bool mHandleMuted : 1; // Guessed name
#endif
  bool mStopping : 1;
};
#if RSTL_RETAIL_CORRUPTION
CHECK_SIZEOF(CAudioVoice, 0x80)
#else
CHECK_SIZEOF(CAudioVoice, 0x70)
#endif
#if RSTL_RETAIL_CORRUPTION
NESTED_CHECK_SIZEOF(CAudioVoice, CChildVoice, 0x94)
#else
NESTED_CHECK_SIZEOF(CAudioVoice, CChildVoice, 0x6c)
#endif

#endif // _CAUDIOVOICE
