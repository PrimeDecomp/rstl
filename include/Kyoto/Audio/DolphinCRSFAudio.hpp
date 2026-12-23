#ifndef _DOLPHINCRSFAUDIO
#define _DOLPHINCRSFAUDIO

#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "dolphin/hw_regs.h"
#include "Kyoto/Audio/g721.h"
#include "Kyoto/Platform.h"
#include "rstl/auto_ptr.hpp"
#include "rstl/string.hpp"
#include "rstl/vector.hpp"

class CDvdRequest;

class CRSFAudio {
public:
  CRSFAudio(const rstl::string& audioFile, const int loopStart, const int loopEnd);
  ~CRSFAudio();

  const bool IsFullyLoaded() const;
#if RSTL_RSF_AUDIO_MIX_OUT
  void StartMixOut();
  void StopMixOut();
#else
  void Play();
  void Stop();
#endif

  // Guessed names for the balanced Wii audio-suppression API.
  static void PushMute();
  static void PopMute();

  static void MixCallback(IF_TARGET_PC(short* output, size_t frames, u32 rate, u32 channels));
  void DoMix(IF_TARGET_PC(short* output, size_t frames, u32 rate, u32 channels));

  void Decode(ushort* out, const ushort* in, int numSamples);
  void DecodeMonoAndMix(ushort* out, const ushort* in, int numSamples, int startSample,
                        int sampleEnd, int sampleStart, int vol, g72x_state& state);
  void SetVolume(uchar vol);

private:
  rstl::string mFilepath;
  int mRsfRem;
  int mRsfLength;
  int mCurSamp;
  int mLoopStartSamp;
  int mLoopEndSamp;
  int mCurBuf;
  rstl::auto_ptr< uchar > mDmaBufferA;
  rstl::auto_ptr< uchar > mDmaBufferB;
  rstl::vector< rstl::auto_ptr< CDvdRequest > > mDvdRequests;
  rstl::vector< rstl::auto_ptr< uchar > > mBuffers;
  g72x_state mLeftState;
  g72x_state mRightState;
  ushort mVolume;
#if defined(TARGET_PC)
  u32 mAudioPhase = 0;
  short mAudioHistory[2][2] = {};
  short mAudioPair[4] = {};
  u32 mAudioPairRead = 2;
  bool mAudioPrimed = false;
#endif
};

CHECK_SIZEOF(CRSFAudio, 0xC4)

#endif // _DOLPHINCRSFAUDIO
