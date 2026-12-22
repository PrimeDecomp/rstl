#ifndef _IANIMREADER
#define _IANIMREADER
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Math/CQuaternion.hpp"
#include "Kyoto/Math/CVector3f.hpp"

#include "Kyoto/Animation/CAdvancementDeltas.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Animation/CPOIFilter.hpp"
#include "Kyoto/Animation/CSteadyStateAnimInfo.hpp"

#include "Kyoto/Particles/CParticleData.hpp"

#include "rstl/auto_ptr.hpp"

#include "rstl/math.hpp"
#include "rstl/optional_object.hpp"
#include "rstl/ownership_transfer.hpp"
#include "rstl/string.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CPrimitive.hpp"
#endif

struct SAdvancementResults {

  CCharAnimTime mRemTime;
  CAdvancementDeltas mDeltas;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  const CAdvancementDeltas& GetAdvancementDeltas() const { return mDeltas; }
#endif
  SAdvancementResults() {}
  explicit SAdvancementResults(const CCharAnimTime& time)
  : mRemTime(time)
#if !RSTL_PRIME1
  , mDeltas(CVector3f::Zero(), CQuaternion::NoRotation())
#endif
  {
  }
  SAdvancementResults(const CCharAnimTime& time, const CAdvancementDeltas& deltas)
  : mRemTime(time), mDeltas(deltas) {}

  const CCharAnimTime& GetRemainder() const { return mRemTime; }
  static SAdvancementResults RemainderOnly(const CCharAnimTime& time) {
    return SAdvancementResults(time);
  }
};
CHECK_SIZEOF(SAdvancementResults, 0x24)

struct CAnimTreeEffectiveContribution {
  // Guessed name; what identifies the contributing primitive.
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  typedef CPrimitive TPrimitive;
#else
  typedef rstl::string TPrimitive;
#endif

  float mContributionWeight;
  TPrimitive mPrimitive;
  CSteadyStateAnimInfo mSsInfo;
  CCharAnimTime mRemTime;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint x58_; // Guessed name; copied by the native copy constructor.
#else
  u32 mDbIdx;
#endif

public:
  CAnimTreeEffectiveContribution(float cweight, const TPrimitive& primitive,
                                 const CSteadyStateAnimInfo& ssInfo, const CCharAnimTime& remTime
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
                                 ,
                                 u32 dbIdx
#endif
                                 )
  : mContributionWeight(cweight)
  , mPrimitive(primitive)
  , mSsInfo(ssInfo)
  , mRemTime(remTime)
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mDbIdx(dbIdx)
#endif
  {
  }

  float GetContributionWeight() const { return mContributionWeight; }

  const TPrimitive& GetPrimitive() const { return mPrimitive; }
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::string& GetPrimitiveName() const { return mPrimitive; }
#endif
  const CSteadyStateAnimInfo& GetSteadyStateAnimInfo() const { return mSsInfo; }
  const CCharAnimTime& GetTimeRemaining() const { return mRemTime; }

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  u32 GetAnimDatabaseIndex() const { return mDbIdx; }
#endif
  float GetPhase() const {
    return rstl::min_val(rstl::max_val(1.f - mRemTime / mSsInfo.GetDuration(), 0.f), 1.f);
  }
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CAnimTreeEffectiveContribution, 0x60)
#endif

class CSegId;
class CSegIdList;
class CBoolPOINode;
class CInt32POINode;
class CParticlePOINode;
class CSoundPOINode;
class CSegStatementSet;
class CCharLayoutInfo;
class CJointData_LinearStorage;
class CAssetPOINode;
class CAssetSoundPOINode;
class CVisibilityAnimationDataReader;

class IAnimReader {
public:
  virtual ~IAnimReader();
  virtual bool IsCAnimTreeNode() const;
  virtual SAdvancementResults VAdvanceView(const CCharAnimTime& a) = 0;

  virtual CCharAnimTime VGetTimeRemaining() const = 0;
  virtual CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const = 0;
  virtual bool VHasOffset(const CSegId& seg) const = 0;
  virtual CVector3f VGetOffset(const CSegId& seg) const = 0;
  virtual CQuaternion VGetRotation(const CSegId& seg) const = 0;
  virtual uint VGetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                               uint iterator, TPOIFilter filter) const = 0;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  virtual uint VGetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                                uint iterator, TPOIFilter filter) const = 0;
#endif

  virtual uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut,
                                   uint capacity, uint iterator, TPOIFilter filter) const = 0;

  virtual uint VGetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                                uint iterator, TPOIFilter filter) const = 0;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  virtual uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut,
                                     uint capacity, uint iterator,
                                     TPOIFilter filter) const = 0; // Guessed name
  virtual uint VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                                uint iterator, TPOIFilter filter) const = 0; // Guessed name
#endif
  virtual bool VGetBoolPOIState(TPOIName name) const = 0;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  virtual s32 VGetInt32POIState(TPOIName name) const = 0;
#endif
  virtual CParticleData::EParentedMode VGetParticlePOIState(TPOIName name) const = 0;

  virtual void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut) const = 0;
  virtual void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                                   const CCharAnimTime& time) const = 0;
#if !RSTL_PRIME1
  // Guessed names.
  virtual void VGetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& data,
                                    const CCharAnimTime& time) const;
  virtual void VGetJointData_Linear(const CCharLayoutInfo& layout,
                                    CJointData_LinearStorage& data) const;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  virtual const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtCurrentTime() const = 0; // Guessed name
  virtual const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtTime(const CCharAnimTime& time) const = 0; // Guessed name
#endif
#endif

  virtual rstl::ownership_transfer< IAnimReader > VClone() const = 0;
  virtual rstl::optional_object< rstl::ownership_transfer< IAnimReader > > VSimplified();
  rstl::optional_object< rstl::ownership_transfer< IAnimReader > > Simplified() {
    return VSimplified();
  }
  virtual void VSetPhase(float phase) = 0;
  virtual SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                                     const CCharAnimTime& startOffset) const;
  rstl::ownership_transfer< IAnimReader > Clone() const { return VClone(); }
  SAdvancementResults AdvanceView(const CCharAnimTime& time) { return VAdvanceView(time); }
  CCharAnimTime GetTimeRemaining() const { return VGetTimeRemaining(); }
  CSteadyStateAnimInfo GetSteadyStateAnimInfo() const { return VGetSteadyStateAnimInfo(); }
  bool GetBoolPOIState(TPOIName name) const { return VGetBoolPOIState(name); }

  uint GetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                      uint iterator, TPOIFilter filter) const;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint GetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const;
#endif

  uint GetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                          uint iterator, TPOIFilter filter) const;

  uint GetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  uint GetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut, uint capacity,
                            uint iterator, TPOIFilter filter) const; // Guessed name
  uint GetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const;                 // Guessed name
  const CVisibilityAnimationDataReader* GetVisibilityDataAtCurrentTime() const; // Guessed name
  const CVisibilityAnimationDataReader*
  GetVisibilityDataAtTime(const CCharAnimTime& time) const; // Guessed name
#endif
#if RSTL_PRIME1
  bool HasOffset(const CSegId& seg) const { return VHasOffset(seg); }
  CVector3f GetOffset(const CSegId& seg) const { return VGetOffset(seg); }
  CQuaternion GetRotation(const CSegId& seg) const { return VGetRotation(seg); }
  SAdvancementResults GetAdvancementResults(const CCharAnimTime& a, const CCharAnimTime& b) const {
    return VGetAdvancementResults(a, b);
  }
  void GetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut) const {
    VGetSegStatementSet(list, setOut);
  }
  void GetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                          const CCharAnimTime& time) const {
    VGetSegStatementSet(list, setOut, time);
  }
  void SetPhase(float phase) { VSetPhase(phase); }
  s32 GetInt32POIState(TPOIName name) const { return VGetInt32POIState(name); }
  CParticleData::EParentedMode GetParticlePOIState(TPOIName name) const {
    return VGetParticlePOIState(name);
  }
#endif
};
DECLARE_FULL_SIZE_FOR(IAnimReader, 0x4)
CHECK_SIZEOF(IAnimReader, IAnimReader_FULL_SIZE)

#endif // _IANIMREADER
