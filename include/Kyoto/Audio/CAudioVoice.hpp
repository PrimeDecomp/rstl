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
    CChildVoice(const CAudioChannel& channel, CAudioSampleDescription& description, bool panned,
                float duration);
    CChildVoice(const CChildVoice& other);
    ~CChildVoice();
    void Stop();                                                  // Guessed name
    void SetMuted(bool muted);                                    // Guessed name
    const CAudioSampleDescription& GetSampleDescription() const;  // Guessed name
    float GetAudibility() const;                                  // Guessed name
    void SetMinimumMaximumDistance(float minimum, float maximum); // Guessed name
    void SetPaused(bool paused);                                  // Guessed name
    void SetPositionAndVelocity(const CVector3f& position,
                                const CVector3f& velocity); // Guessed name
    bool IsPlaying() const;                                 // Guessed name
    void SetSpeakerMixSecondAxis(float pan);                // Guessed name
    void SetPan(float pan);                                 // Guessed name
    void SetVolume(float volume);                           // Guessed name
    void SetPitchBend(float pitch);                         // Guessed name
    void StopWithFade();                                    // Guessed name
    void Update(float dt, float voiceElapsed);              // Guessed name
    int CalculatePlaybackFrequency(float pitchBend) const;  // Guessed name

  private:
    CAudioChannel mChannel;
    CAudioSampleDescription& mDescription;
    rstl::reserved_vector< CVector3f, 5 > mRolloffPoints;
    float mDuration;
    float mElapsed;
    float mFadeElapsed;
    int mPitch;
    float mVolume;
    float mPitchBend;
    float mPan;
    float mSurroundPan;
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
  float GetMaximumChildAudibility();                                                 // Guessed name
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
  bool IsPaused() const { // Guessed name
#if RSTL_KYOTO_AUDIO_HANDLE_PAUSE
    return mHandlePaused || mPaused;
#else
    return mPaused;
#endif
  }

#if RSTL_RETAIL_CORRUPTION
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
  float x34_;
#endif
  CVector3f mPosition;
  CVector3f mVelocity;
  int mAreaId;
#if RSTL_RETAIL_CORRUPTION
  int x54_;
  int x58_;
#endif
  int mContext;
#if RSTL_RETAIL_CORRUPTION
  int x60_;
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
NESTED_CHECK_SIZEOF(CAudioVoice, CChildVoice, 0x6c)

#endif // _CAUDIOVOICE
