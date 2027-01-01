#ifndef _CAUDIOSAMPLEHANDLE
#define _CAUDIOSAMPLEHANDLE

#include "FMOD/fmod.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/types.h"

class CVector3f;

class CAudioSampleHandle {
public:
  CAudioSampleHandle(FMOD::Channel* channel);
  operator bool() const { return mChannel != nullptr; }
  bool IsPlaying() const;
  void Stop();
  void SetMuted(bool muted);                                                         // Guessed name
  void SetPaused(bool paused);                                                       // Guessed name
#if RSTL_KYOTO_DEBUG_BUILD
  float GetAudibility() const;                                                       // Guessed name
#endif
  void SetVolume(const float& volume);                                               // Guessed name
  void SetPlaybackFrequency(int frequency);                                          // Guessed name
  int GetSampleBaseFrequency() const;                                                // Guessed name
#if RSTL_RETAIL_CORRUPTION
  CVector3f GetPosition() const; // Guessed name
  void SetPriority(int priority); // Guessed name
  void SetReverb(int bus, float amount); // Guessed name
  void SetLowPassFrequency(int frequency); // Guessed name
  void SetSamplePosition(uint position); // Guessed name
  void SetPanLevel(float level); // Guessed name
  void SetDopplerLevel(float level); // Guessed name
  void SetChannelGroup(FMOD::ChannelGroup* group); // Guessed name
#endif
  void SetPosition(const CVector3f& position);                                       // Guessed name
  void SetPositionAndVelocity(const CVector3f& position, const CVector3f& velocity); // Guessed name
  void SetMinimumMaximumDistance(float minimum, float maximum);                      // Guessed name
  void SetDistanceRolloffPoints(FMOD_VECTOR* points, int count);                     // Guessed name
  void SetSpeakerMixCoordinates(float pan, float surroundPan);                       // Guessed name

private:
  FMOD::Channel* mChannel;
};
CHECK_SIZEOF(CAudioSampleHandle, 0x4)

#endif // _CAUDIOSAMPLEHANDLE
