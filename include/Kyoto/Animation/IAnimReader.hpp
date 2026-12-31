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

// Guessed name; what identifies the contributing primitive of an animation tree.
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CPrimitive.hpp"
typedef CPrimitive TContributingPrimitive;
#else
typedef rstl::string TContributingPrimitive;
#endif

struct SAdvancementResults {

  CCharAnimTime mRemTime;
  CAdvancementDeltas mDeltas;
  const CAdvancementDeltas& GetAdvancementDeltas() const { return mDeltas; }
  SAdvancementResults() {}
  explicit SAdvancementResults(const CCharAnimTime& time) : mRemTime(time) {}
  SAdvancementResults(const CCharAnimTime& time, const CAdvancementDeltas& deltas)
  : mRemTime(time), mDeltas(deltas) {}

  const CCharAnimTime& GetRemainder() const { return mRemTime; }
  static SAdvancementResults RemainderOnly(const CCharAnimTime& time) {
    return SAdvancementResults(time);
  }
};
CHECK_SIZEOF(SAdvancementResults, 0x24)

struct CAnimTreeEffectiveContribution {
  float mContributionWeight;
  TContributingPrimitive mPrimitive;
  CSteadyStateAnimInfo mSsInfo;
  CCharAnimTime mRemTime;
#if !RSTL_RETAIL_CORRUPTION
  u32 mDbIdx;
#endif

public:
  CAnimTreeEffectiveContribution(float cweight, const TContributingPrimitive& primitive,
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

  const TContributingPrimitive& GetPrimitive() const { return mPrimitive; }
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::string& GetPrimitiveName() const { return mPrimitive; }
#endif
  const CSteadyStateAnimInfo& GetSteadyStateAnimInfo() const { return mSsInfo; }
  const CCharAnimTime& GetTimeRemaining() const { return mRemTime; }

#if !RSTL_RETAIL_CORRUPTION
  u32 GetAnimDatabaseIndex() const { return mDbIdx; }
#endif
  float GetPhase() const {
    return rstl::min_val(rstl::max_val(1.f - mRemTime / mSsInfo.GetDuration(), 0.f), 1.f);
  }
};
CHECK_SIZEOF(CAnimTreeEffectiveContribution,
             RSTL_RETAIL_CORRUPTION ? 0x50 : (RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x60 : 0x38))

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

// Guessed name; the argument type that keeps rstl::max_val from copying the times.
#if RSTL_PRIME1
typedef CCharAnimTime TMaxAnimTime;
#else
typedef const CCharAnimTime& TMaxAnimTime;
#endif

class IAnimReader {
public:
  virtual ~IAnimReader();
#if RSTL_RETAIL_CORRUPTION
  virtual SAdvancementResults VAdvanceView(const CCharAnimTime& time) = 0;
  virtual CCharAnimTime VGetTimeRemaining() const = 0;
  virtual uint VGetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* nodes,
                                   uint capacity, uint iterator, TPOIFilter filter) const = 0;
  virtual uint VGetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* nodes,
                                     uint capacity, uint iterator, TPOIFilter filter) const = 0;
  virtual uint VGetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* nodes,
                                uint capacity, uint iterator, TPOIFilter filter) const = 0;
  virtual void VGetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& data,
                                    const CCharAnimTime& time) const;
  virtual void VGetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& data) const;
  virtual SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                                      const CCharAnimTime& startOffset) const = 0;
  // Guessed name
  virtual SAdvancementResults VGetRootAdvancementResults(const CCharAnimTime& time,
                                                          const CCharAnimTime& startOffset) const {
    return VGetAdvancementResults(time, startOffset);
  }
  virtual bool IsCAnimTreeNode() const;
  virtual CCharAnimTime VGetCurrentTime() const = 0; // Guessed name
  virtual CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const = 0;
  virtual bool VHasOffset(const CSegId& seg) const = 0;
  virtual CVector3f VGetOffset(const CSegId& seg) const = 0;
  virtual CQuaternion VGetRotation(const CSegId& seg) const = 0;
  virtual CParticleData::EParentedMode VGetParticlePOIState(TPOIName name) const = 0;
  virtual void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut) const = 0;
  virtual void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& setOut,
                                   const CCharAnimTime& time) const = 0;
  virtual const CVisibilityAnimationDataReader* VGetVisibilityDataAtCurrentTime() const = 0;
  virtual const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtTime(const CCharAnimTime& time) const = 0;
  virtual rstl::ownership_transfer< IAnimReader > VClone() const = 0;
  virtual rstl::optional_object< rstl::ownership_transfer< IAnimReader > > VSimplified();
  virtual float VGetPhase() const = 0; // Guessed name
  virtual void VSetPhase(float phase) = 0;
#else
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
  virtual void VSetPhase(float phase) = 0;
  virtual SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                                     const CCharAnimTime& startOffset) const;
#endif
  rstl::optional_object< rstl::ownership_transfer< IAnimReader > > Simplified() {
    return VSimplified();
  }
  rstl::ownership_transfer< IAnimReader > Clone() const { return VClone(); }
  SAdvancementResults AdvanceView(const CCharAnimTime& time) { return VAdvanceView(time); }
  CCharAnimTime GetTimeRemaining() const { return VGetTimeRemaining(); }
  CSteadyStateAnimInfo GetSteadyStateAnimInfo() const { return VGetSteadyStateAnimInfo(); }
#if RSTL_RETAIL_CORRUPTION
  CCharAnimTime GetCurrentTime() const { return VGetCurrentTime(); }
#else
  bool GetBoolPOIState(TPOIName name) const { return VGetBoolPOIState(name); }

  uint GetBoolPOIList(const CCharAnimTime& time, CBoolPOINode* listOut, uint capacity,
                      uint iterator, TPOIFilter filter) const;
  uint GetInt32POIList(const CCharAnimTime& time, CInt32POINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const;
#endif

  uint GetParticlePOIList(const CCharAnimTime& time, CParticlePOINode* listOut, uint capacity,
                          uint iterator, TPOIFilter filter) const;

#if !RSTL_RETAIL_CORRUPTION
  uint GetSoundPOIList(const CCharAnimTime& time, CSoundPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const;
#endif
  uint GetAssetSoundPOIList(const CCharAnimTime& time, CAssetSoundPOINode* listOut, uint capacity,
                            uint iterator, TPOIFilter filter) const; // Guessed name
  uint GetAssetPOIList(const CCharAnimTime& time, CAssetPOINode* listOut, uint capacity,
                       uint iterator, TPOIFilter filter) const;                 // Guessed name
  const CVisibilityAnimationDataReader* GetVisibilityDataAtCurrentTime() const; // Guessed name
  const CVisibilityAnimationDataReader*
  GetVisibilityDataAtTime(const CCharAnimTime& time) const; // Guessed name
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
  CParticleData::EParentedMode GetParticlePOIState(TPOIName name) const {
    return VGetParticlePOIState(name);
  }
};
DECLARE_FULL_SIZE_FOR(IAnimReader, 0x4)
CHECK_SIZEOF(IAnimReader, IAnimReader_FULL_SIZE)

#endif // _IANIMREADER
