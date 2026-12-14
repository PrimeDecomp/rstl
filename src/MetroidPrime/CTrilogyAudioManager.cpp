#include "MetroidPrime/CTrilogyAudioManager.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Audio/CDSPStream.hpp"
#include "Kyoto/Audio/CStreamAudioManager.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/CDvdFile.hpp"

static const char skScreenshotAudio[] = "/audio/UI_Screenshot.dsp";
static const char skSilverCreditAudio[] = "/audio/Credit_Acquired_Silver.dsp";
static const char skPurpleCreditAudio[] = "/audio/Credit_Acquired_Purple.dsp";
static const char* const skAudioFiles[] = {
    skScreenshotAudio,
    skSilverCreditAudio,
    skPurpleCreditAudio,
};
static const SND_STREAMID skInvalidStreamId = static_cast< SND_STREAMID >(-1);

CTrilogyAudioManager::CTrilogyAudioManager()
: mRequests(kAS_Count, rstl::single_ptr< CDvdRequest >()), mState(kLS_Unloaded) {}

CTrilogyAudioManager::~CTrilogyAudioManager() {
  if (mState == kLS_Loading) {
    for (int i = 0; i < mRequests.size(); ++i) {
      mRequests[i]->PostCancelRequest();
    }
    FreeBuffers();
  } else {
    Unload();
  }
}

void CTrilogyAudioManager::Preload() {
  if (mState != kLS_Unloaded) {
    return;
  }

  for (int i = 0; i < kAS_Count; ++i) {
    SStream& stream = mStreams[i];
    stream.mActive = false;
    stream.mDelay = 0.f;
    stream.mId = skInvalidStreamId;
    stream.mStream = static_cast< EAudioStream >(i);
    if (CDvdFile::FileExists(skAudioFiles[i])) {
      CDvdFile file(skAudioFiles[i]);
      const uint size = (file.Length() + 31) & ~31;
      stream.mBuffer = static_cast< dspadpcm_header* >(
          CMemory::Alloc(size, static_cast< IAllocator::EHint >(6)));
      CBasics::ZeroMemory(stream.mBuffer, size);
      mRequests[i] = file.SyncRead(stream.mBuffer, size);
    }
  }
  mState = kLS_Loading;
}

void CTrilogyAudioManager::Play(EAudioStream stream) { Play(stream, 0.f); }

void CTrilogyAudioManager::Play(EAudioStream stream, float delay) {
  if (stream < 0 || stream > kAS_PurpleCredit) {
    return;
  }
  Stop(stream);
  SStream& entry = mStreams[stream];
  entry.mDelay = delay;
  entry.mActive = true;
  entry.mId = skInvalidStreamId;
  entry.mStream = stream;
  if (delay <= 0.f) {
    Start(stream);
  }
}

void CTrilogyAudioManager::Update(float dt) {
  switch (mState) {
  case kLS_Loaded:
    UpdateStreams(dt);
    break;
  case kLS_Loading:
    PollLoad();
    break;
  default:
    break;
  }
}

void CTrilogyAudioManager::PollLoad() {
  for (int i = 0; i < mRequests.size(); ++i) {
    if (!mRequests[i]->IsComplete()) {
      return;
    }
  }
  mRequests.clear();
  mRequests.resize(kAS_Count);
  mState = kLS_Loaded;
}

void CTrilogyAudioManager::UpdateStreams(float dt) {
  for (int i = 0; i < kAS_Count; ++i) {
    SStream& stream = mStreams[i];
    if (stream.mActive) {
      if (stream.mDelay > 0.f) {
        stream.mDelay -= dt;
        if (stream.mDelay <= 0.f) {
          Start(i);
          stream.mDelay = 0.f;
        }
      }
    } else if (stream.mId != skInvalidStreamId) {
      Stop(i);
    }
  }
}

void CTrilogyAudioManager::Stop(int stream) {
  if (stream < 0 || stream > kAS_PurpleCredit) {
    return;
  }
  SStream& entry = mStreams[stream];
  if (entry.mId != skInvalidStreamId) {
    sndStreamDeactivate(entry.mId);
    sndStreamFree(entry.mId);
    entry.mActive = false;
    entry.mId = skInvalidStreamId;
  }
}

void CTrilogyAudioManager::Start(int stream) {
  if (stream < 0 || stream > kAS_PurpleCredit) {
    return;
  }
  Stop(stream);
  SStream& entry = mStreams[stream];
  dspadpcm_header* buffer = entry.mBuffer;
  entry.mId = sndStreamAllocEx(0xff, buffer + 1, buffer->mNumSamples, buffer->mSampleRate,
                               CStreamAudioManager::GetSfxVolume(), 0x40, 0, 0, 0, 0,
                               SND_STREAM_ADPCM | SND_STREAM_MANUALARAMUPD, UpdateStreamCallback,
                               stream, reinterpret_cast< SND_ADPCMSTREAM_INFO* >(buffer->mCoef));
}

bool CTrilogyAudioManager::Unload() {
  switch (mState) {
  case kLS_Loading:
    return false;
  case kLS_Unloaded:
    return true;
  case kLS_Loaded:
    StopAll();
    return true;
  }
  return false;
}

void CTrilogyAudioManager::FreeBuffers() {
  for (int i = 0; i < kAS_Count; ++i) {
    CMemory::Free(mStreams[i].mBuffer);
  }
}

void CTrilogyAudioManager::StopAll() {
  for (int i = 0; i < kAS_Count; ++i) {
    Stop(i);
  }
  FreeBuffers();
  mState = kLS_Unloaded;
}

u32 CTrilogyAudioManager::UpdateStreamCallback(void*, u32 firstSize, void*, u32 secondSize,
                                               u32 stream) {
  if (gpTrilogyAudioManager == nullptr) {
    return 0;
  }
  SStream& entry = gpTrilogyAudioManager->mStreams[stream];
  if (!entry.mActive) {
    return 0;
  }
  const uint samples = entry.mBuffer->mNumSamples;
  uint threshold = 2 * entry.mBuffer->mSampleRate / 100;
  if (entry.mStream == kAS_Screenshot) {
    threshold = samples - threshold * 90;
  }
  if (firstSize + secondSize >= threshold) {
    entry.mActive = false;
    return samples;
  }
  return 0;
}
