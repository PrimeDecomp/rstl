#ifndef _CANIMSOURCEREADER
#define _CANIMSOURCEREADER
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimSource.hpp"

#include "Kyoto/Animation/CAnimSourceReaderBase.hpp"
#include "Kyoto/Animation/TSubAnimTypeToken.hpp"

class CAnimSourceInfo : public IAnimSourceInfo {
public:
  explicit CAnimSourceInfo(const TSubAnimTypeToken< CAnimSource >& source) : mSource(source) {}

  // IAnimSourceInfo
#if RSTL_PRIME1
  bool HasPOIData() const override { return mSource->HasPOIData(); }
  const rstl::vector< CBoolPOINode >& GetBoolPOIStream() const override {
    return mSource->GetBoolPOIStream();
  }
  const rstl::vector< CInt32POINode >& GetInt32POIStream() const override {
    return mSource->GetInt32POIStream();
  }
  const rstl::vector< CParticlePOINode >& GetParticlePOIStream() const override {
    return mSource->GetParticlePOIStream();
  }
  const rstl::vector< CSoundPOINode >& GetSoundPOIStream() const override {
    return mSource->GetSoundPOIStream();
  }
#endif
  CCharAnimTime GetAnimationDuration() const override { return mSource->GetAnimationDuration(); }

#if !RSTL_PRIME1
  bool HasScaleData() const override { return mSource->HasScaleData(); }
#endif

private:
  TSubAnimTypeToken< CAnimSource > mSource;
};
CHECK_CHILD_SIZEOF(CAnimSourceInfo, IAnimSourceInfo, 0x10)

class CAnimSourceReader : public CAnimSourceReaderBase {
public:
  CAnimSourceReader(const TSubAnimTypeToken< CAnimSource >& source, const CCharAnimTime& time,
                    const CAnimPOIData* poiData);
#if !RSTL_PRIME1

  // IAnimReader
  ~CAnimSourceReader() override;
#endif
  SAdvancementResults VAdvanceView(const CCharAnimTime& time) override;

#if RSTL_RETAIL_CORRUPTION
  CCharAnimTime VGetCurrentTime() const override;
  float VGetPhase() const override;
#endif
  CCharAnimTime VGetTimeRemaining() const override;
  CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const override;
  bool VHasOffset(const CSegId& seg) const override;
  CVector3f VGetOffset(const CSegId& seg) const override;
  CQuaternion VGetRotation(const CSegId& seg) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                           const CCharAnimTime& time) const override;
#if !RSTL_PRIME1
  void VGetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& data,
                            const CCharAnimTime& time) const override;
  void VGetJointData_Linear(const CCharLayoutInfo& layout,
                            CJointData_LinearStorage& data) const override;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CVisibilityAnimationDataReader* VGetVisibilityDataAtCurrentTime() const override;
  const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtTime(const CCharAnimTime& time) const override;
#endif
#endif

  rstl::ownership_transfer< IAnimReader > VClone() const override;
  void VSetPhase(float phase) override;
  SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                             const CCharAnimTime& startOffset) const override;

  virtual CVector3f VGetOffset(const CSegId& seg, const CCharAnimTime& time) const;
  virtual bool VSupportsReverseView() const;
  virtual SAdvancementResults VReverseView(const CCharAnimTime& time);
  CAnimSourceReader(const TSubAnimTypeToken< CAnimSource >& source, const CCharAnimTime& time);

private:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CAnimSourceReader(
      const TSubAnimTypeToken< CAnimSource >& source, const CAnimPOIData* poiData,
#if RSTL_RETAIL_CORRUPTION
      const CCharAnimTime& time, const CSteadyStateAnimInfo& steadyStateInfo,
      int passedParticleCount, int passedAssetSoundCount, int passedAssetCount,
      const rstl::vector< rstl::pair< uint, CParticleData::EParentedMode > >& particleStates)
  : CAnimSourceReaderBase(rs_new_line_in("CAnimSourceReader.H", 85) CAnimSourceInfo(source),
                          poiData, time, passedParticleCount, passedAssetSoundCount,
                          passedAssetCount, particleStates)
#else
      const CCharAnimTime& time, const CSteadyStateAnimInfo& steadyStateInfo, int passedBoolCount,
      int passedParticleCount, int passedSoundCount, int passedAssetSoundCount,
      int passedAssetCount, const rstl::vector< rstl::pair< uint, bool > >& boolStates,
      const rstl::vector< rstl::pair< uint, CParticleData::EParentedMode > >& particleStates)
  : CAnimSourceReaderBase(rs_new_line_in("CAnimSourceReader.H", 85) CAnimSourceInfo(source),
                          poiData, time, passedBoolCount, passedParticleCount, passedSoundCount,
                          passedAssetSoundCount, passedAssetCount, boolStates, particleStates)
#endif
#else
  CAnimSourceReader(
      const TSubAnimTypeToken< CAnimSource >& source,
      IF_NOT_RSTL_PRIME1(const CAnimPOIData* poiData, ) const CCharAnimTime& time,
      const CSteadyStateAnimInfo& steadyStateInfo, int passedBoolCount, int passedIntCount,
      int passedParticleCount, int passedSoundCount,
      const rstl::vector< rstl::pair< TStoredPOIName, bool > >& boolStates,
      const rstl::vector< rstl::pair< TStoredPOIName, int > >& intStates,
      const rstl::vector< rstl::pair< TStoredPOIName, CParticleData::EParentedMode > >&
          particleStates)
  : CAnimSourceReaderBase(rs_new_line_in("CAnimSourceReader.H", 85) CAnimSourceInfo(source),
                          IF_NOT_RSTL_PRIME1(poiData, ) time, passedBoolCount, passedIntCount,
                          passedParticleCount, passedSoundCount, boolStates, intStates,
                          particleStates)
#endif
  , mSource(source)
  , mSteadyStateInfo(steadyStateInfo) {
  }

  TSubAnimTypeToken< CAnimSource > mSource;
  CSteadyStateAnimInfo mSteadyStateInfo;
};
CHECK_CHILD_SIZEOF(CAnimSourceReader, CAnimSourceReaderBase,
                   RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x38 : 0x28)

#endif // _CANIMSOURCEREADER
