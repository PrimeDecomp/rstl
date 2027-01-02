#include "Kyoto/Audio/CAudioSample.hpp"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Audio/CAudioManager.hpp"
#include "Kyoto/Audio/CFMODSampleSupport.hpp"
#include "Kyoto/CFactoryFnReturn.hpp"
#include "Kyoto/CVParamTransfer.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#if RSTL_RETAIL_CORRUPTION
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/CDvdFile.hpp"
#include "Kyoto/CResFactory.hpp"
#include "string.h"

uint ToLittleEndian32(uint value) {
  const uchar* bytes = reinterpret_cast< const uchar* >(&value);
  return uint(bytes[0]) | (uint(bytes[1]) << 8) | (uint(bytes[2]) << 16) | (uint(bytes[3]) << 24);
}
#endif

CAudioSample::CAudioSample(const rstl::auto_ptr< uchar >& data, int size, const SObjectTag& tag)
#if RSTL_RETAIL_CORRUPTION
: mSound(nullptr), mMode(0), mFileBacked(false) {
  if (data.owner()) {
    mData = data.release();
  } else {
    mData = static_cast< uchar* >(CMemory::Alloc(
        size, IAllocator::EHint(IAllocator::kHI_RoundUpLen | IAllocator::kHI_MEM2)));
    CBasics::CopyMemoryAndStore(mData.get(), data.get(), size);
  }
  const rstl::single_ptr< uchar >& bytes = mData;
#else
: mSound(nullptr), mMode(0), mName() {
  const rstl::auto_ptr< uchar >& bytes = data;
#endif
  FMOD::System* system = CAudioManager::mpFMODSystem;
  CMemoryInStream in(bytes.get(), size);
  if (in.ReadUint32() != 'CSMP') {
    RS_WARNING_PRINT_ADDED("Invalid audio type\n");
    return;
  }
  in.ReadInt32();
  uchar flags = 0;
  bool done = false;
  while (!done) {
    const uint chunk = in.ReadUint32();
    const int chunkSize = in.ReadInt32();
    switch (chunk) {
    case 'NAME': {
#if RSTL_RETAIL_CORRUPTION
      const rstl::string name(in);
#else
      mName = rstl::string(in);
      const rstl::string& name = mName;
#endif
      for (int i = 0; i < chunkSize - static_cast< int >(name.size()) - 1; ++i) {
        in.ReadUint8();
      }
      break;
    }
    case 'INFO': {
#if RSTL_RETAIL_CORRUPTION
      in.ReadUint8();
#else
      x8_ = in.ReadUint8();
#endif
      flags = in.ReadUint8();
      in.ReadUint16();
      in.ReadFloat();
      in.ReadFloat();
      for (int i = 0; i < chunkSize - 12; ++i) {
        in.ReadUint8();
      }
      break;
    }
    case 'DATA': {
      const void* sampleData = bytes.get() + in.GetReadPosition();
#if RSTL_RETAIL_CORRUPTION
      mMode = FMOD_3D | 0x08000000;
#else
      mMode = FMOD_3D;
#endif
      mMode |= FMOD_3D_CUSTOMROLLOFF;
      mMode |= (flags & 1) ? FMOD_LOOP_NORMAL : 0;
      mSound = CFMODSampleSupport::CreateSoundFromMemory(system, sampleData, chunkSize, mMode, tag);
      mSound->set3DMinMaxDistance(0.0001f, 1.f);
      done = true;
      break;
    }
    default:
      for (int i = 0; i < chunkSize; ++i) {
        in.ReadUint8();
      }
      break;
    }
  }
}

#if RSTL_RETAIL_CORRUPTION
CAudioSample::CAudioSample(const rstl::string& name, CResFactory* factory, ELoadAs loadAs,
                           EPanMode pan)
: mSound(nullptr), mMode(0), mFileBacked(true) {
  const int headerSize = 0x60;
  mData = static_cast< uchar* >(CMemory::Alloc(
      headerSize, IAllocator::EHint(IAllocator::kHI_RoundUpLen | IAllocator::kHI_MEM2)));
  mHeaderSize = headerSize;
  if (CDvdFile::FileExists(name.data())) {
    CDvdFile file(name.data());
    mRequest = file.AsyncRead(mData.get(), headerSize, 0);
  } else if (factory != nullptr) {
    const SObjectTag tag('STRM', CAssetId(name.data()));
    if (factory->CanBuild(tag)) {
      mRequest = factory->GetResLoader().LoadResourcePartAsync(
          tag, 0, headerSize, reinterpret_cast< char* >(mData.get()), 0);
    }
  }

  FMOD::System* system = CAudioManager::mpFMODSystem;
  FMOD_CREATESOUNDEXINFO info;
  memset(&info, 0, sizeof(info));
  info.cbsize = sizeof(info);
  const FMOD_MODE panMode = pan == kPM_2D ? FMOD_2D : FMOD_3D | FMOD_3D_CUSTOMROLLOFF;
  const FMOD_MODE mode = panMode | FMOD_HARDWARE | FMOD_NONBLOCKING | 0x08000000;
  if (loadAs == kLA_Stream) {
    system->createStream(name.data(), mode, &info, &mSound);
  } else {
    system->createSound(name.data(), mode, &info, &mSound);
  }
}
#endif

CAudioSample::~CAudioSample() {
  if (mSound != nullptr && CAudioManager::mpFMODSystem != nullptr) {
    mSound->release();
  }
}

#if RSTL_RETAIL_CORRUPTION
bool CAudioSample::IsReady() const {
  if (mSound == nullptr) {
    return false;
  }
  FMOD_OPENSTATE state;
  mSound->getOpenState(&state, nullptr, nullptr);
  return state == FMOD_OPENSTATE_READY;
}

void CAudioSample::ApplyLoopMode(ELoopMode loop) const {
  if (!mRequest) {
    return;
  }
  if (loop == kLM_Default) {
    if (mRequest->IsComplete() && mData) {
      const uchar* data = mData.get();
      if (*reinterpret_cast< const uint* >(data) == 'FSB3') {
        const uint mode = ToLittleEndian32(*reinterpret_cast< const uint* >(data + 0x48));
        if ((mode & FMOD_LOOP_NORMAL) == FMOD_LOOP_NORMAL) {
          mSound->setMode(FMOD_LOOP_NORMAL);
        }
      } else if (*reinterpret_cast< const short* >(data + 0xc) == 1) {
        mSound->setMode(FMOD_LOOP_NORMAL);
      }
    }
  } else {
    mSound->setMode(FMOD_LOOP_OFF);
  }
  mRequest = nullptr;
  mData = nullptr;
}

CAudioSampleHandle CAudioSample::PlaySound(EPauseState pause, ESpeakerState speaker,
                                           NAudioManager::EVolumeGroup group, ELoopMode loop) const {
  if (mSound == nullptr) {
    return CAudioSampleHandle(nullptr);
  }
  FMOD::Channel* channel = nullptr;
  FMOD::System* system = CAudioManager::mpFMODSystem;
  mSound->setMode(FMOD_2D);
  ApplyLoopMode(loop);
  system->playSound(FMOD_CHANNEL_FREE, mSound, true, &channel);
  if (speaker == kSS_Speaker) {
    channel->setPriority(0);
    channel->setSpeakerEnabled(true);
  } else {
    if (mFileBacked) {
      channel->setPriority(0);
      CAudioManager::Update(0.f);
    }
    channel->setChannelGroup(CAudioManager::GetChannelGroup(group));
  }
  CAudioSampleHandle result(channel);
  result.SetReverb(0, 0.f);
  result.SetReverb(1, 0.f);
  result.SetPaused(pause == kPS_Paused);
  return result;
}

CAudioSampleHandle CAudioSample::PlaySpatial(const CVector3f& position, float minimum, float maximum,
                                             EPauseState pause, NAudioManager::EVolumeGroup group) const {
  if (mSound == nullptr) {
    return CAudioSampleHandle(nullptr);
  }
  FMOD::Channel* channel = nullptr;
  FMOD::System* system = CAudioManager::mpFMODSystem;
  mSound->setMode(FMOD_3D);
  ApplyLoopMode(kLM_Default);
  system->playSound(FMOD_CHANNEL_FREE, mSound, true, &channel);
  CAudioSampleHandle result(channel);
  if (mFileBacked) {
    channel->setPriority(0);
    CAudioManager::Update(0.f);
  }
  channel->setChannelGroup(CAudioManager::GetChannelGroup(group));
  result.SetMinimumMaximumDistance(minimum, maximum);
  result.SetPosition(position);
  result.SetReverb(0, 0.f);
  result.SetReverb(1, 0.f);
  result.SetPaused(pause == kPS_Paused);
  return result;
}
#else
CAudioSampleHandle CAudioSample::CreatePannedChannel(bool paused) const {
  FMOD::Sound* sound = mSound;
  if (sound == nullptr) {
    return CAudioSampleHandle(nullptr);
  }
  FMOD::System* system = CAudioManager::mpFMODSystem;
  FMOD::Channel* channel = nullptr;
  sound->setMode(FMOD_2D);
  system->playSound(FMOD_CHANNEL_FREE, mSound, true, &channel);
  channel->setPaused(paused);
  return CAudioSampleHandle(channel);
}

CAudioSampleHandle CAudioSample::CreateSpatialChannel(const CVector3f& position, float minimum,
                                                 float maximum, bool paused) const {
  FMOD::Sound* sound = mSound;
  if (sound == nullptr) {
    return CAudioSampleHandle(nullptr);
  }
  FMOD::System* system = CAudioManager::mpFMODSystem;
  FMOD::Channel* channel = nullptr;
  sound->setMode(FMOD_3D);
  system->playSound(FMOD_CHANNEL_FREE, mSound, true, &channel);
  CAudioSampleHandle result(channel);
  result.SetMinimumMaximumDistance(minimum, maximum);
  result.SetPosition(position);
  result.SetPaused(paused);
  return result;
}
#endif

#if RSTL_RETAIL_CORRUPTION
// Guessed name
CFactoryFnReturn AudioSampleFactory(const SObjectTag& tag, const rstl::auto_ptr< uchar >* buffers,
                                    const int* sizes, int count, const CVParamTransfer& param) {
  return rs_new_line(227) CAudioSample(buffers[0], sizes[0], tag);
}

const SMemoryFactoryRegistration skAudioSampleFactory('CSMP', AudioSampleFactory,
                                                       IAllocator::kHI_MEM2);
#else
// Guessed name
CFactoryFnReturn AudioSampleFactory(const SObjectTag& tag, const rstl::auto_ptr< uchar >& data,
                                    int size, const CVParamTransfer& param) {
  return rs_new_line(227) CAudioSample(data, size, tag);
}
#endif
