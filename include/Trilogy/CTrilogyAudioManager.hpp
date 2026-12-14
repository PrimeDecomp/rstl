#ifndef _CTRILOGYAUDIOMANAGER
#define _CTRILOGYAUDIOMANAGER

#include "rstl/static_assert.hpp"

#include "musyx/musyx.h"
#include "rstl/reserved_vector.hpp"
#include "rstl/single_ptr.hpp"

class CDvdRequest;
struct dspadpcm_header;

class CTrilogyAudioManager {
public:
  // The type name is exported in the Wii CHUDMemoParms constructor signature.
  enum EAudioStream {
    kAS_None = -1,
    kAS_Screenshot,
    kAS_SilverCredit,
    kAS_PurpleCredit,
    kAS_Count,
  };

  CTrilogyAudioManager();
  ~CTrilogyAudioManager();

  void Preload();
  void Play(EAudioStream stream);
  void Play(EAudioStream stream, float delay);
  void Update(float dt);

private:
  enum ELoadState {
    kLS_Unloaded,
    kLS_Loading,
    kLS_Loaded,
  };

  struct SStream {
    dspadpcm_header* mBuffer;
    bool mActive : 1;
    SND_STREAMID mId;
    EAudioStream mStream;
    float mDelay;
  };

  void PollLoad();
  void UpdateStreams(float dt);
  void Stop(int stream);
  void Start(int stream);
  bool Unload();
  void FreeBuffers();
  void StopAll();

  static u32 UpdateStreamCallback(void* first, u32 firstSize, void* second, u32 secondSize,
                                  u32 stream);

  rstl::reserved_vector< rstl::single_ptr< CDvdRequest >, kAS_Count > mRequests;
  ELoadState mState;
  SStream mStreams[kAS_Count];
};
CHECK_SIZEOF(CTrilogyAudioManager, 0x50)

extern CTrilogyAudioManager* gpTrilogyAudioManager;

#endif // _CTRILOGYAUDIOMANAGER
