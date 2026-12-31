#ifndef _CCHARACTERAUDIOMANAGER
#define _CCHARACTERAUDIOMANAGER

#include "rstl/listpool.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Audio/CAudioHandle.hpp"
#include "Kyoto/Audio/CSoundEvaluator.hpp"
#include "Kyoto/CAssetId.hpp"
#include "Kyoto/TToken.hpp"

#include "rstl/pair.hpp"
#include "rstl/vector.hpp"

class IObjectStore;
class CAnimData;
class CAssetIdList;
class CAssetSoundPOINode;
class CAudioSoundEffect;
class CTransform4f;

// Guessed name. Per-character CAUD playback state embedded in CAnimData at 0x80.
class CCharacterAudioManager {
public:
  CCharacterAudioManager(IObjectStore* store, const CAssetIdList& preloads);
  ~CCharacterAudioManager();

  bool HasLoopingSound(CAssetId sound, int index) const; // Guessed name
  void UpdateActiveSounds(float dt, const CAnimData& animData,
                          const CTransform4f& worldTransform); // Guessed name
  void StopSoundsByIndex(int index);                           // Guessed name
  void StopLoopingSoundsByIndex(int index);                    // Guessed name
  void StopSoundByAssetAndIndex(CAssetId sound, int index);    // Guessed name
  void StartSound(const CAssetSoundPOINode& poi, const CTransform4f& worldTransform,
                  const CAnimData& animData, int areaId, int index); // Guessed name

private:
  // Guessed names throughout this native record.
  class SActiveSound {
  public:
    SActiveSound(const CAssetSoundPOINode& poi, const CTransform4f& worldTransform,
                 const CAnimData& animData, int areaId,
                 const TLockedToken< CAudioSoundEffect >& sound, int index);
    bool IsPlaying() const;
    void Stop();
    void Update(float dt, const CAnimData& animData, const CTransform4f& worldTransform);
    s32 GetIndex() const { return mIndex; }
    bool IsExclusive() const { return mExclusive; }
    bool IsLooping() const { return mHandle.IsLooping(); }
    CAssetId GetSoundAsset() const { return mSoundAsset; }

    CAssetId mSoundAsset;
    s32 mIndex;
    rstl::rc_ptr< CSoundEvaluator > mVolumeEvaluator;
    rstl::rc_ptr< CSoundEvaluator > mPitchEvaluator;
    CSegId mLocator;
    CAudioHandle mHandle;
#if RSTL_RETAIL_CORRUPTION
    int x28_;
#endif
    int mAreaId;
    float mPriority;
#if RSTL_RETAIL_CORRUPTION
    float x34_;
    bool mExclusive : 1;
    bool x38_1 : 1;
    bool x38_2 : 1;
#else
    bool mExclusive;
#endif
  };
#if RSTL_RETAIL_CORRUPTION
  typedef char SActiveSoundSizeCheck[sizeof(SActiveSound) == 0x40 ? 1 : -1];
#else
  typedef char SActiveSoundSizeCheck[sizeof(SActiveSound) == 0x30 ? 1 : -1];
#endif

  typedef rstl::listpool< SActiveSound, 8 > CActiveSounds;
  typedef rstl::pair< CAssetId, TLockedToken< CAudioSoundEffect > > CPreloadedSound;

  IObjectStore* mStore;                      // Guessed name
  CActiveSounds mActiveSounds;               // Guessed name
  float mExclusivePriority;                  // Guessed name
  CAssetId mExclusiveSound;                  // Guessed name
  rstl::vector< CPreloadedSound > mPreloads; // Guessed name
};
CHECK_SIZEOF(CCharacterAudioManager, 0x40)

#endif // _CCHARACTERAUDIOMANAGER
