#ifndef _CCECHARACTERINFO
#define _CCECHARACTERINFO

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CAnimation.hpp"
#include "Kyoto/Animation/CNamedAnimPOIData.hpp"
#include "Kyoto/Animation/CPASDatabase.hpp"
#include "Kyoto/Animation/CParticleResData.hpp"
#include "Kyoto/CAssetId.hpp"
#include "Kyoto/CAssetIdList.hpp"
#include "Kyoto/Math/CAABox.hpp"

#include "Corruption/MetroidPrime/CJointCollisionDescription.hpp"
#else
#include "Kyoto/Particles/CEffectComponent.hpp"

#include "Kyoto/Animation/CPASDatabase.hpp"
#include "Kyoto/IObjectStore.hpp"
#include "Kyoto/Math/CAABox.hpp"
#endif

#if RSTL_RETAIL_CORRUPTION
#include "rstl/map.hpp"
#endif
#include "rstl/pair.hpp"
#include "rstl/string.hpp"
#include "rstl/vector.hpp"

class CInputStream;

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
// Guessed name
class ICECharacterInfo {
public:
#if RSTL_RETAIL_CORRUPTION
  typedef rstl::map< uint, rstl::pair< CAssetId, CAssetId > > TModelMap; // Guessed name
#endif
  virtual ~ICECharacterInfo() {}
  virtual const rstl::vector< CNamedAnimPOIData >& GetNamedPOIEntries() const = 0;
  virtual int MapAnimationIndex(int index) const = 0; // Guessed name
  virtual void AppendAnimationIndices(rstl::vector< uint >& out) const = 0;
#if !RSTL_RETAIL_CORRUPTION
  virtual const rstl::string& GetName() const = 0;
#endif
  virtual const CPASDatabase& GetPASDatabase() const = 0;
  virtual const CParticleResData& GetParticleResData() const = 0;
  virtual const CAssetIdList& GetAssetIdList() const = 0;
  virtual CAABox GetBoundsForAssetKey(const CAssetId& id) const = 0;
  virtual CAABox GetCombinedAssetBounds() const = 0;
#if !RSTL_RETAIL_CORRUPTION
  virtual rstl::string GetAnimationNameByIndex(uint index) const = 0;
#endif
  virtual CAssetId GetModelId() const = 0;
  virtual CAssetId GetSkinRulesId() const = 0;
#if RSTL_RETAIL_CORRUPTION
  virtual const TModelMap& GetModelMap() const = 0; // Guessed name
#endif
  virtual bool GetFlagByIndex(uint index) const = 0;
  virtual const rstl::vector< CJointCollisionDescription >*
  FindCollisionDescriptions(const rstl::string& name) const = 0;
#if RSTL_RETAIL_CORRUPTION
  virtual uint GetCollisionListCount() const = 0; // Guessed name
#endif
};
class CCECharacterInfo : public ICECharacterInfo {
public:
  typedef ::CParticleResData CParticleResData;
  // Guessed name
  typedef rstl::pair< CAssetId, CAABox > TAssetBounds;
  typedef rstl::pair< rstl::string, rstl::vector< CJointCollisionDescription > > TCollisionDescList;
  typedef rstl::vector< TCollisionDescList >::const_iterator TCollisionDescIterator; // Guessed name
  explicit CCECharacterInfo(CInputStream& in);
  // ICECharacterInfo
  ~CCECharacterInfo() override;
  const CParticleResData& GetParticleResData() const override { return mParticleRes; }
  const CAssetIdList& GetAssetIdList() const override { return mAssetIdList; }
  const CPASDatabase& GetPASDatabase() const override { return mPasDatabase; }
#if !RSTL_RETAIL_CORRUPTION
  const rstl::string& GetName() const override { return mName; }
#endif
  const rstl::vector< CNamedAnimPOIData >& GetNamedPOIEntries() const override {
    return mNamedPOIEntries;
  }
  int MapAnimationIndex(int index) const override;
  void AppendAnimationIndices(rstl::vector< uint >& out) const override;
  CAABox GetBoundsForAssetKey(const CAssetId& id) const override;
  CAABox GetCombinedAssetBounds() const override;
#if !RSTL_RETAIL_CORRUPTION
  rstl::string GetAnimationNameByIndex(uint index) const override;
#endif
  CAssetId GetModelId() const override { return mModelId; }
  CAssetId GetSkinRulesId() const override { return mSkinRulesId; }
#if RSTL_RETAIL_CORRUPTION
  const TModelMap& GetModelMap() const override { return mModelMap; } // Guessed name
#endif
  bool GetFlagByIndex(uint index) const override;
  const rstl::vector< CJointCollisionDescription >*
  FindCollisionDescriptions(const rstl::string& name) const override;
#if RSTL_RETAIL_CORRUPTION
  uint GetCollisionListCount() const override { return mCollisionDescs.size(); }
#endif
  CAssetId GetCharLayoutInfoId() const { return mCharLayoutInfoId; }
  CAssetId GetAnimSetId() const { return mAnimSetId; } // Guessed name
  const rstl::vector< CAnimation >& GetAnimations() const { return mAnimations; }
  int GetCharacterIndex() const { return mCharacterIndex; } // Guessed name
  bool GetAnimatedScale() const { return mFlag; }           // Guessed name
private:
  uchar mVersion;
  uchar mCharacterIndex; // Guessed name
#if !RSTL_RETAIL_CORRUPTION
  rstl::string mName;
#endif
  CAssetId mModelId;
  CAssetId mSkinRulesId;
#if RSTL_RETAIL_CORRUPTION
  CAssetId mLegacyModelId;     // Guessed name
  CAssetId mLegacySkinRulesId; // Guessed name
  TModelMap mModelMap;         // Guessed name
#endif
  CAssetId mCharLayoutInfoId;
  CAssetId mAnimSetId; // Guessed name
  CPASDatabase mPasDatabase;
  CParticleResData mParticleRes;
  rstl::vector< CNamedAnimPOIData > mNamedPOIEntries;
  rstl::vector< CAnimation > mAnimations;
  rstl::vector< TAssetBounds > mAssetBounds; // Sorted by asset id.
  bool mFlag;                                // Guessed name
  rstl::vector< bool > mFlags;
  rstl::vector< TCollisionDescList > mCollisionDescs; // Sorted by name.
  CAssetIdList mAssetIdList;
};
CHECK_SIZEOF(CCECharacterInfo, RSTL_RETAIL_CORRUPTION ? 0x108 : 0x128)
namespace rstl {
RSTL_DECLARE_BITWISE_CONSTRUCTION(CCECharacterInfo::TAssetBounds)
}
#else
class CCECharacterInfo {
public:
  typedef rstl::vector< CEffectComponent > CEffectComponents;
  class CParticleResData {
  public:
    CParticleResData(CInputStream& in, ushort tableCount);
    CParticleResData(const rstl::vector< CAssetId >& part, const rstl::vector< CAssetId >& swhc,
                     const rstl::vector< CAssetId >& elscA, const rstl::vector< CAssetId >& spsc,
                     const rstl::vector< CAssetId >& srsc, const rstl::vector< CAssetId >& elscB)
    : mPart(part), mSwhc(swhc), mElscA(elscA), mSpsc(spsc), mSrsc(srsc), mElscB(elscB) {}
    const rstl::vector< CAssetId >& GetParts() const { return mPart; }
    const rstl::vector< CAssetId >& GetSwooshes() const { return mSwhc; }
    const rstl::vector< CAssetId >& GetElectrics() const { return mElscA; }
    const rstl::vector< CAssetId >& GetSpawnSystems() const { return mSpsc; }
    const rstl::vector< CAssetId >& GetSortedSystems() const { return mSrsc; }

  private:
    rstl::vector< CAssetId > mPart;
    rstl::vector< CAssetId > mSwhc;
    rstl::vector< CAssetId > mElscA;
    rstl::vector< CAssetId > mSpsc;
    rstl::vector< CAssetId > mSrsc;
    rstl::vector< CAssetId > mElscB;
  };

  explicit CCECharacterInfo(CInputStream& in);
  CCECharacterInfo(const CCECharacterInfo& other);

  CAssetId GetModelId() const { return mCmdl; }
  CAssetId GetSkinRulesId() const { return mCksr; }
  CAssetId GetCharLayoutInfoId() const { return mCinf; }
  CAssetId GetIceModelId() const { return mCmdlOverlay; }
  CAssetId GetIceSkinRulesId() const { return mCksrOverlay; }
  CAssetId GetSpatialPrimitiveId() const { return mSpatialPrimitiveId; }
  bool GetAnimatedScale() const { return mAnimatedScale; }
  uint GetDefaultAnimation() const { return mDefaultAnimation; }
  const CPASDatabase& GetPASDatabase() const { return mPasDatabase; }
  const CParticleResData& GetParticleResData() const;
  const rstl::vector< uint >& GetAnimationIndexList() const;
  // Guessed name
  const rstl::vector< rstl::pair< int, rstl::string > >& GetAnimationInfo() const {
    return mAnimInfo;
  }
  const rstl::vector< rstl::pair< rstl::string, CAABox > >& GetAnimBBoxList() const {
    return mAabbs;
  }
  const rstl::vector< rstl::pair< uint, CAABox > >& GetAnimBoundsById() const {
    return mAnimBoundsById;
  }
  typedef rstl::vector< rstl::pair< rstl::string, CEffectComponents > > TEffectList;
  const TEffectList& GetEffects() const { return mEffects; }

private:
  ushort mTableCount;
  rstl::string mName;
  CAssetId mCmdl;
  CAssetId mCksr;
  CAssetId mCinf;
  rstl::vector< rstl::pair< int, rstl::string > > mAnimInfo;
  CPASDatabase mPasDatabase;
  CParticleResData mPartRes;
  uint mDefaultAnimation;
  rstl::vector< rstl::pair< rstl::string, CAABox > > mAabbs;
  TEffectList mEffects;
  CAssetId mCmdlOverlay;
  CAssetId mCksrOverlay;
  rstl::vector< uint > mAnimIdxs;
  CAssetId mSpatialPrimitiveId; // Guessed name: CSPP resource.
  bool mAnimatedScale;          // Guessed name.
  rstl::vector< rstl::pair< uint, CAABox > > mAnimBoundsById;
};
CHECK_SIZEOF(CCECharacterInfo, 0xf8)
NESTED_CHECK_SIZEOF(CCECharacterInfo, CParticleResData, 0x60)

namespace rstl {
template <> struct vector_copy_construction_policy< pair< uint, CAABox > > {
  enum { value = true };
  static void copy_n(pair< uint, CAABox >* src, int n, pair< uint, CAABox >* dest) {
    pair< uint, CAABox >* cur = dest;
    for (int remaining = n; remaining != 0; --remaining, ++src, ++cur) {
      *cur = *src;
    }
  }
};
} // namespace rstl
#endif

#endif // _CCECHARACTERINFO
