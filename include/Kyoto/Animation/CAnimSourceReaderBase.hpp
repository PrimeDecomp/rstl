#ifndef _CANIMSOURCEREADERBASE
#define _CANIMSOURCEREADERBASE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/IAnimReader.hpp"
#include "Kyoto/Animation/IAnimSourceInfo.hpp"
#include "rstl/object_owner.hpp"
#include "rstl/pair.hpp"
#include "rstl/set.hpp"
#include "rstl/vector.hpp"

class CAnimPOIData;

class CAnimSourceReaderBase : public IAnimReader {
public:
#if !RSTL_ECHOES
  ~CAnimSourceReaderBase() override {}
#else
  ~CAnimSourceReaderBase() override;
#endif
#if RSTL_RETAIL_CORRUPTION
  CCharAnimTime VGetCurrentTime() const override;
#endif
#if !RSTL_RETAIL_CORRUPTION
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const override;
#endif
  uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                           uint iterator, TPOIFilter filter) const override;
#if !RSTL_RETAIL_CORRUPTION
  uint VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut, uint capacity,
                             uint iterator, TPOIFilter filter) const override;
  uint VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#else
  uint VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
  s32 VGetInt32POIState(TPOIName name) const override;
#endif
#if !RSTL_RETAIL_CORRUPTION
  bool VGetBoolPOIState(TPOIName name) const override;
#endif
  CParticleData::EParentedMode VGetParticlePOIState(TPOIName name) const override;

  CAnimSourceReaderBase(const rstl::ownership_transfer< IAnimSourceInfo >& sourceInfo
                            IF_NOT_RSTL_PRIME1(, const CAnimPOIData* poiData))
  : mSourceInfo(sourceInfo) IF_NOT_RSTL_PRIME1(, mPOIData(poiData))
  , mCurTime(0.f)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#if !RSTL_RETAIL_CORRUPTION
  , mPassedBoolCount(0)
#endif
  , mPassedParticleCount(0)
#if !RSTL_RETAIL_CORRUPTION
  , mPassedSoundCount(0)
#endif
  , mPassedAssetSoundCount(0)
  , mPassedAssetCount(0)
#endif
  {
  }

  CAnimSourceReaderBase(
      const rstl::ownership_transfer< IAnimSourceInfo >& sourceInfo,
      IF_NOT_RSTL_PRIME1(const CAnimPOIData* poiData, ) const CCharAnimTime& time,
#if !RSTL_RETAIL_CORRUPTION
      int passedBoolCount,
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
      int passedIntCount,
#endif
      int passedParticleCount,
#if !RSTL_RETAIL_CORRUPTION
      int passedSoundCount,
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      int passedAssetSoundCount, int passedAssetCount,
#endif
#if !RSTL_RETAIL_CORRUPTION
      const rstl::vector< rstl::pair< TStoredPOIName, bool > >& boolStates,
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
      const rstl::vector< rstl::pair< TStoredPOIName, int > >& intStates,
#endif
      const rstl::vector< rstl::pair< TStoredPOIName, CParticleData::EParentedMode > >&
          particleStates)
  : mSourceInfo(sourceInfo) IF_NOT_RSTL_PRIME1(, mPOIData(poiData))
  , mCurTime(time)
#if !RSTL_RETAIL_CORRUPTION
  , mPassedBoolCount(passedBoolCount)
#endif
  , mPassedParticleCount(passedParticleCount)
#if !RSTL_RETAIL_CORRUPTION
  , mPassedSoundCount(passedSoundCount)
  , mBoolStates(boolStates)
#endif
  , mParticleStates(particleStates)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mPassedAssetSoundCount(passedAssetSoundCount)
  , mPassedAssetCount(passedAssetCount)
#else
  , mPassedIntCount(passedIntCount)
  , mInt32States(intStates)
#endif
  {
  }

  void PostConstruct(const CCharAnimTime& time);
  // Guessed name
  void ResetPassedPOICounts() {
#if !RSTL_RETAIL_CORRUPTION
    mPassedBoolCount = 0;
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
    mPassedIntCount = 0;
#endif
    mPassedParticleCount = 0;
#if !RSTL_RETAIL_CORRUPTION
    mPassedSoundCount = 0;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    mPassedAssetSoundCount = 0;
    mPassedAssetCount = 0;
#endif
  }
  void UpdatePOIStates();
  const IAnimSourceInfo& AnimSource() const { return *mSourceInfo; }
  const CCharAnimTime& GetCurTime() const { return mCurTime; }

  // Guessed names; where the points of interest of the animation come from.
#if RSTL_PRIME1
  typedef IAnimSourceInfo TPOISource;
  const TPOISource& GetPOISource() const { return *mSourceInfo; }
  template < typename T >
  static bool HasPOIData(const T& info) {
    return info.HasPOIData();
  }
#else
  typedef CAnimPOIData TPOISource;
  const TPOISource& GetPOISource() const { return *mPOIData; }
  template < typename T >
  static bool HasPOIData(const T&) {
    return true;
  }
#endif

protected:
#if !RSTL_RETAIL_CORRUPTION
  rstl::set< rstl::pair< TStoredPOIName, int > > GetUniqueBoolPOIs() const;
  rstl::set< rstl::pair< TStoredPOIName, int > > GetUniqueInt32POIs() const;
#endif
  rstl::set< rstl::pair< TStoredPOIName, int > > GetUniqueParticlePOIs() const;

  rstl::object_owner< IAnimSourceInfo > mSourceInfo;
#if !RSTL_PRIME1
  const CAnimPOIData* mPOIData;
#endif
  CCharAnimTime mCurTime;
#if !RSTL_RETAIL_CORRUPTION
  int mPassedBoolCount;
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  int mPassedIntCount;
#endif
  int mPassedParticleCount;
#if !RSTL_RETAIL_CORRUPTION
  int mPassedSoundCount;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  int mPassedAssetSoundCount; // Guessed name
  int mPassedAssetCount;      // Guessed name
#endif
#if !RSTL_RETAIL_CORRUPTION
  rstl::vector< rstl::pair< TStoredPOIName, bool > > mBoolStates;
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< rstl::pair< TStoredPOIName, int > > mInt32States;
#endif
  rstl::vector< rstl::pair< TStoredPOIName, CParticleData::EParentedMode > > mParticleStates;
};
CHECK_CHILD_SIZEOF(CAnimSourceReaderBase, IAnimReader,
                   RSTL_RETAIL_CORRUPTION ? 0x2c
                   : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x48
                   : RSTL_PRIME1                   ? 0x50
                                                   : (RSTL_VERSION >= RSTL_R32J ? 0x48 : 0x54))

#if RSTL_ECHOES
inline CAnimSourceReaderBase::~CAnimSourceReaderBase() {}
#endif

#endif // _CANIMSOURCEREADERBASE
