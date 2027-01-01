#include "Kyoto/Audio/CAudioSampleHandle.hpp"

#include "Kyoto/Math/CMath.hpp"
#include "Kyoto/Math/CVector3f.hpp"

// Guessed name
static float CalculateSpeakerMixCornerGain(float x, float y, float cornerX, float cornerY);

static float CalculateSpeakerMixCornerGain(float x, float y, float cornerX, float cornerY) {
#if RSTL_RETAIL_CORRUPTION
  const float xDist = -(cornerX * x);
  const float yDist = -(cornerY * y);
  const float dx = CMath::Clamp(0.f, xDist, 1.f);
  const float dy = CMath::Clamp(0.f, yDist, 1.f);
  return CMath::Clamp(0.f, 1.f - (dx + dy), 1.f);
#else
  return ((1.f + cornerX * x) + (1.f + cornerY * y)) / 2.f;
#endif
}

CAudioSampleHandle::CAudioSampleHandle(FMOD::Channel* channel) : mChannel(channel) {
  float audibility;
  channel->getAudibility(&audibility);
}

void CAudioSampleHandle::SetPosition(const CVector3f& position) {
  SetPositionAndVelocity(position, CVector3f::Zero());
}

void CAudioSampleHandle::SetPositionAndVelocity(const CVector3f& position, const CVector3f& velocity) {
  FMOD_VECTOR fmodPosition = {position.GetX(), position.GetY(), position.GetZ()};
  FMOD_VECTOR fmodVelocity = {velocity.GetX(), velocity.GetY(), velocity.GetZ()};
  mChannel->set3DAttributes(&fmodPosition, &fmodVelocity);
}

#if RSTL_RETAIL_CORRUPTION
CVector3f CAudioSampleHandle::GetPosition() const {
  FMOD_VECTOR position;
  mChannel->get3DAttributes(&position, nullptr);
  return CVector3f(position.x, position.y, position.z);
}
#endif

void CAudioSampleHandle::SetPaused(bool paused) { mChannel->setPaused(paused); }

void CAudioSampleHandle::SetVolume(const float& volume) { mChannel->setVolume(volume); }

int CAudioSampleHandle::GetSampleBaseFrequency() const {
  FMOD::Sound* sound;
  if (mChannel->getCurrentSound(&sound) == FMOD_OK) {
    float frequency;
    if (sound->getDefaults(&frequency, nullptr, nullptr, nullptr) == FMOD_OK) {
      return frequency;
    }
  }
  return 0;
}

void CAudioSampleHandle::SetPlaybackFrequency(int frequency) { mChannel->setFrequency(frequency); }

void CAudioSampleHandle::Stop() {
  mChannel->stop();
  mChannel = nullptr;
}

bool CAudioSampleHandle::IsPlaying() const {
  if (mChannel == nullptr) {
    return false;
  }
  bool playing;
  mChannel->isPlaying(&playing);
  return playing;
}

void CAudioSampleHandle::SetSpeakerMixCoordinates(float x, float y) {
  const float pan = CMath::Clamp(-1.f, x, 1.f);
  const float surroundPan = CMath::Clamp(-1.f, y, 1.f);
  const float frontLeft = CalculateSpeakerMixCornerGain(pan, surroundPan, -1.f, 1.f);
  const float frontRight = CalculateSpeakerMixCornerGain(pan, surroundPan, 1.f, 1.f);
  const float backLeft = CalculateSpeakerMixCornerGain(pan, surroundPan, -1.f, -1.f);
  const float backRight = CalculateSpeakerMixCornerGain(pan, surroundPan, 1.f, -1.f);
  mChannel->setSpeakerMix(frontLeft, frontRight, 0.f, 0.f, backLeft, backRight, 0.f, 0.f);
}

void CAudioSampleHandle::SetMinimumMaximumDistance(float minimum, float maximum) {
  FMOD_VECTOR position, velocity;
  if (mChannel->get3DAttributes(&position, &velocity) == FMOD_OK) {
    mChannel->set3DMinMaxDistance(minimum, maximum);
    position.x += 0.01f;
    mChannel->set3DAttributes(&position, &velocity);
    position.x -= 0.01f;
    mChannel->set3DAttributes(&position, &velocity);
  }
}

#if RSTL_KYOTO_DEBUG_BUILD
float CAudioSampleHandle::GetAudibility() const {
  float audibility = 0.f;
  mChannel->getAudibility(&audibility);
  return audibility;
}
#endif

void CAudioSampleHandle::SetMuted(bool muted) { mChannel->setMute(muted); }

void CAudioSampleHandle::SetDistanceRolloffPoints(FMOD_VECTOR* points, int count) {
  FMOD_VECTOR* const rolloffPoints = points;
  FMOD_VECTOR position, velocity;
  if (mChannel->get3DAttributes(&position, &velocity) == FMOD_OK) {
    mChannel->set3DCustomRolloff(rolloffPoints, count);
    position.x += 0.01f;
    mChannel->set3DAttributes(&position, &velocity);
    position.x -= 0.01f;
    mChannel->set3DAttributes(&position, &velocity);
  }
}

#if RSTL_RETAIL_CORRUPTION
void CAudioSampleHandle::SetPriority(int priority) { mChannel->setPriority(priority); }

static inline float Interpolate(float a, float b, float t) { return (1.f - t) * a + t * b; }

void CAudioSampleHandle::SetReverb(int bus, float amount) {
  FMOD_REVERB_CHANNELPROPERTIES props = {};
  props.Flags = bus == 0 ? FMOD_REVERB_CHANNELFLAGS_ENVIRONMENT0 : FMOD_REVERB_CHANNELFLAGS_ENVIRONMENT1;
  props.Room = Interpolate(-10000.f, 1000.f, amount);
  mChannel->setReverbProperties(&props);
}

void CAudioSampleHandle::SetLowPassFrequency(int frequency) {
  mChannel->setLowPassFrequency(frequency > 16000 ? -1 : frequency);
}

void CAudioSampleHandle::SetSamplePosition(uint position) {
  mChannel->setPosition(position, FMOD_TIMEUNIT_PCM);
}

void CAudioSampleHandle::SetPanLevel(float level) { mChannel->set3DPanLevel(level); }

void CAudioSampleHandle::SetDopplerLevel(float level) { mChannel->set3DDopplerLevel(level); }

void CAudioSampleHandle::SetChannelGroup(FMOD::ChannelGroup* group) {
  mChannel->setChannelGroup(group);
}
#endif
