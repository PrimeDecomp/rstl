#ifndef _CAUDIOSAMPLE
#define _CAUDIOSAMPLE

#include "Kyoto/Audio/CAudioSampleHandle.hpp"
#include "rstl/auto_ptr.hpp"
#if RSTL_RETAIL_CORRUPTION
#include "Kyoto/CDvdRequest.hpp"
#include "rstl/single_ptr.hpp"
#endif
#include "rstl/static_assert.hpp"
#include "rstl/string.hpp"

struct SObjectTag;

#if RSTL_RETAIL_CORRUPTION
class CResFactory;
struct SMemoryFactoryRegistration;
extern const SMemoryFactoryRegistration skAudioSampleFactory; // Guessed name
namespace NAudioManager {
enum EVolumeGroup { kVG_Default, kVG_Group1, kVG_Group2 }; // Guessed enumerators
}
#endif

class CAudioSample {
public:
  CAudioSample(const rstl::auto_ptr< uchar >& data, int size, const SObjectTag& tag);
  ~CAudioSample();
#if RSTL_RETAIL_CORRUPTION
  // Guessed enumerators
  enum ELoadAs { kLA_Stream, kLA_Sound };
  enum EPanMode { kPM_2D, kPM_3D };
  enum EPauseState { kPS_Playing, kPS_Paused };
  enum ESpeakerState { kSS_Default, kSS_Speaker };
  enum ELoopMode { kLM_Default, kLM_Off };

  CAudioSample(const rstl::string& name, CResFactory* factory, ELoadAs loadAs, EPanMode pan);
  bool IsReady() const;
  CAudioSampleHandle PlaySound(EPauseState pause, ESpeakerState speaker,
                               NAudioManager::EVolumeGroup group, ELoopMode loop) const;
  // Guessed name
  CAudioSampleHandle PlaySpatial(const CVector3f& position, float minimum, float maximum,
                                 EPauseState pause, NAudioManager::EVolumeGroup group) const;
#else
  CAudioSampleHandle CreateSpatialChannel(const CVector3f& position, float minimum, float maximum,
                                     bool paused) const; // Guessed name
  CAudioSampleHandle CreatePannedChannel(bool paused) const;  // Guessed name
#endif

private:
#if RSTL_RETAIL_CORRUPTION
  void ApplyLoopMode(ELoopMode loop) const; // Guessed name

  mutable rstl::single_ptr< uchar > mData;
  mutable rstl::single_ptr< CDvdRequest > mRequest;
  FMOD::Sound* mSound;
  FMOD_MODE mMode;
  int mHeaderSize;
  bool mFileBacked : 1;
#else
  FMOD::Sound* mSound;
  FMOD_MODE mMode;
  int x8_;
  rstl::string mName;
#endif
};
#if RSTL_RETAIL_CORRUPTION
CHECK_SIZEOF(CAudioSample, 0x18)
#else
CHECK_SIZEOF(CAudioSample, 0x1c)
#endif

#endif // _CAUDIOSAMPLE
