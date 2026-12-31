#ifndef _CAUDIOHANDLE
#define _CAUDIOHANDLE

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

class CVector3f;

class CAudioHandle {
public:
  CAudioHandle();
  CAudioHandle(int voiceIndex);

  int GetVoiceIndex() const; // Guessed name
#if RSTL_RETAIL_CORRUPTION
  static const CAudioHandle& NullHandle() {
    static const CAudioHandle nullHandle;
    return nullHandle;
  }
#else
  static CAudioHandle NullHandle() { return CAudioHandle(); }
#endif
#if RSTL_RETAIL_CORRUPTION
  CAudioHandle(const CAudioHandle& other);
  CAudioHandle& operator=(const CAudioHandle& other);
  ~CAudioHandle();
  void SetNull();
  void Stop();
#else
  void operator=(const CAudioHandle& other) { mID = other.mID; }
#endif
  bool operator==(const CAudioHandle& other) const { return mID == other.mID; }
  bool operator!=(const CAudioHandle& other) const { return mID != other.mID; }
  operator bool() const { return mID != 0; }
#if !RSTL_RETAIL_CORRUPTION
  void Clear() { mID = 0; }
  // Guessed name
  void StopWithFade();
#endif
  void SetVolume(float volume);
#if RSTL_RETAIL_CORRUPTION
  void SetTranslation(const CVector3f& position);
  void SetTranslationAndVelocity(const CVector3f& position, const CVector3f& velocity);
  void SetTranslationAndFrameDelta(const CVector3f& position, const CVector3f& delta, float dt);
#else
  // Guessed name
  void SetPosition(const CVector3f& position);
  // Guessed name
  void SetPositionAndScaledVelocity(const CVector3f& position, const CVector3f& velocity,
                                    float scale);
#endif
  float GetCharacterSoundPriority() const;                                           // Guessed name
  bool IsExclusiveCharacterSound() const;                                            // Guessed name
  bool IsLooping() const;                                                            // Guessed name
  float GetElapsedSeconds() const;                                                   // Guessed name
  void SetPitchBend(float pitch);                                                    // Guessed name
  void SetPan(float pan);                                                            // Guessed name
#if RSTL_RETAIL_CORRUPTION
  bool IsPlaying() const;
#else
  bool IsActiveAndNotStopping() const;                                               // Guessed name
#endif
  void SetMinimumMaximumDistance(float minimum, float maximum);                      // Guessed name
  void SetSurroundPan(float pan);                                                    // Guessed name

#if !RSTL_RETAIL_CORRUPTION
  void SetPositionAndVelocity(const CVector3f& position, const CVector3f& velocity); // Guessed name
#endif

private:
  uint mID;
#if RSTL_RETAIL_CORRUPTION
  mutable bool mStopOnDestruction : 1; // Guessed name
  uint GetId() const; // Guessed name
#endif
  static uint mRefCount;
};
#if RSTL_RETAIL_CORRUPTION
CHECK_SIZEOF(CAudioHandle, 0x8)
#else
CHECK_SIZEOF(CAudioHandle, 0x4)
#endif

#endif // _CAUDIOHANDLE
