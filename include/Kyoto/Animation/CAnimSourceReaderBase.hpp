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
#if RSTL_PRIME1 || RSTL_KYOTO_ANIMATION_ASSET_SETS
  ~CAnimSourceReaderBase() override {}
#else
  ~CAnimSourceReaderBase() override;
#endif
  uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const override;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#endif
  uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                           uint iterator, TPOIFilter filter) const override;
  uint VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut, uint capacity,
                             uint iterator, TPOIFilter filter) const override;
  uint VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                        uint iterator, TPOIFilter filter) const override;
#endif
  bool VGetBoolPOIState(TPOIName name) const override;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  s32 VGetInt32POIState(TPOIName name) const override;
#endif
  CParticleData::EParentedMode VGetParticlePOIState(TPOIName name) const override;

  CAnimSourceReaderBase(const rstl::ownership_transfer< IAnimSourceInfo >& sourceInfo
#if !RSTL_PRIME1
                        ,
                        const CAnimPOIData* poiData
#endif
                        )
  : mSourceInfo(sourceInfo)
#if !RSTL_PRIME1
  , mPOIData(poiData)
#endif
  , mCurTime(0.f)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mPassedBoolCount(0)
  , mPassedParticleCount(0)
  , mPassedSoundCount(0)
  , mPassedAssetSoundCount(0)
  , mPassedAssetCount(0)
#endif
  {
  }

  CAnimSourceReaderBase(
      const rstl::ownership_transfer< IAnimSourceInfo >& sourceInfo,
#if !RSTL_PRIME1
      const CAnimPOIData* poiData,
#endif
      const CCharAnimTime& time, int passedBoolCount,
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
      int passedIntCount,
#endif
      int passedParticleCount, int passedSoundCount,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      int passedAssetSoundCount, int passedAssetCount,
#endif
      const rstl::vector< rstl::pair< TStoredPOIName, bool > >& boolStates,
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
      const rstl::vector< rstl::pair< TStoredPOIName, int > >& intStates,
#endif
      const rstl::vector< rstl::pair< TStoredPOIName, CParticleData::EParentedMode > >&
          particleStates)
  : mSourceInfo(sourceInfo)
#if !RSTL_PRIME1
  , mPOIData(poiData)
#endif
  , mCurTime(time)
  , mPassedBoolCount(passedBoolCount)
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mPassedIntCount(passedIntCount)
#endif
  , mPassedParticleCount(passedParticleCount)
  , mPassedSoundCount(passedSoundCount)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mPassedAssetSoundCount(passedAssetSoundCount)
  , mPassedAssetCount(passedAssetCount)
#endif
  , mBoolStates(boolStates)
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mInt32States(intStates)
#endif
  , mParticleStates(particleStates) {
  }

  void PostConstruct(const CCharAnimTime& time);
  void UpdatePOIStates();
#if RSTL_PRIME1
  const IAnimSourceInfo& AnimSource() const { return *mSourceInfo; }
  const CCharAnimTime& GetCurTime() const { return mCurTime; }
#endif

protected:
  rstl::set< rstl::pair< TStoredPOIName, int > > GetUniqueBoolPOIs() const;
  rstl::set< rstl::pair< TStoredPOIName, int > > GetUniqueInt32POIs() const;
  rstl::set< rstl::pair< TStoredPOIName, int > > GetUniqueParticlePOIs() const;

  rstl::object_owner< IAnimSourceInfo > mSourceInfo;
#if !RSTL_PRIME1
  const CAnimPOIData* mPOIData;
#endif
  CCharAnimTime mCurTime;
  int mPassedBoolCount;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  int mPassedIntCount;
#endif
  int mPassedParticleCount;
  int mPassedSoundCount;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  int mPassedAssetSoundCount; // Guessed name
  int mPassedAssetCount;      // Guessed name
#endif
  rstl::vector< rstl::pair< TStoredPOIName, bool > > mBoolStates;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< rstl::pair< TStoredPOIName, int > > mInt32States;
#endif
  rstl::vector< rstl::pair< TStoredPOIName, CParticleData::EParentedMode > > mParticleStates;
};
CHECK_CHILD_SIZEOF(CAnimSourceReaderBase, IAnimReader,
                   RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x48
                   : RSTL_PRIME1                   ? 0x50
                                                   : (RSTL_VERSION >= RSTL_R32J ? 0x48 : 0x54))

#if !RSTL_PRIME1 && !RSTL_KYOTO_ANIMATION_ASSET_SETS
inline CAnimSourceReaderBase::~CAnimSourceReaderBase() {}
#endif

#endif // _CANIMSOURCEREADERBASE
