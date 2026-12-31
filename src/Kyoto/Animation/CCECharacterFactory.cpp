#define RS_TTOKEN_FILE "TToken.H"

#include "rstl/RstlVersions.h"

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CCECharacterFactory.hpp"

#include "Corruption/MetroidPrime/CAnimData.hpp"
#include "Corruption/MetroidPrime/CTransitionDatabaseGame.hpp"
#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Animation/CAnimPOIDatabase.hpp"
#include "Kyoto/Animation/CAnimationDatabase.hpp"
#include "Kyoto/Animation/CCharLayoutInfo.hpp"
#include "Kyoto/Animation/CSkinnedModel.hpp"
#include "Kyoto/CFactoryMgr.hpp"
#include "Kyoto/CRandom16.hpp"
#include "Kyoto/CVParamTransfer.hpp"

#if RSTL_RETAIL_CORRUPTION
CCECharacterFactory::CDummyFactory::CDummyFactory(CCECharacterFactory& owner, IObjectStore& store)
: mOwner(owner), mStore(&store) {}
#else
CCECharacterFactory::CDummyFactory::CDummyFactory(IObjectStore& store) : mStore(&store) {}
#endif

rstl::auto_ptr< IObj > CCECharacterFactory::CDummyFactory::Build(const SObjectTag& tag,
                                                                 const CVParamTransfer& params) {
#if RSTL_RETAIL_CORRUPTION
  const CCECharacterInfo& charInfo = mOwner.GetCharacterInfo();
  const uint factoryOption = tag.GetType();
#else
  const int factoryOption = tag.GetType();
  const CVParamTransfer paramCopy(params);
  const CCECharacterInfo& charInfo =
      *static_cast< const TObjOwnerParam< const CCECharacterInfo* >& >(*paramCopy).GetData();
  RS_VERIFY_THROW(
      47, factoryOption >= kFactoryOption_FirstValid && factoryOption <= kFactoryOption_LastValid,
      "Invalid character factory build option!", NULL);
#endif
  switch (factoryOption) {
  case kFactoryOption_SkinnedModel:
    return CFactoryFnReturn(rs_new_line(52) CSkinnedModel(
                                mStore->GetObj(SObjectTag('CMDL', charInfo.GetModelId())),
                                mStore->GetObj(SObjectTag('CSKR', charInfo.GetSkinRulesId())),
                                mStore->GetObj(SObjectTag('CINF', charInfo.GetCharLayoutInfoId()))))
        .GetObjForTransfer();
  }
#if RSTL_RETAIL_CORRUPTION
  const CCECharacterInfo::TModelMap& models = charInfo.GetModelMap();
  const CCECharacterInfo::TModelMap::const_iterator it = models.find(factoryOption);
  if (it != models.end()) {
    const rstl::pair< CAssetId, CAssetId >& ids = it->second;
    return CFactoryFnReturn(rs_new CSkinnedModel(
                                mStore->GetObj(SObjectTag('CMDL', ids.first)),
                                mStore->GetObj(SObjectTag('CSKR', ids.second)),
                                mStore->GetObj(SObjectTag('CINF', charInfo.GetCharLayoutInfoId()))))
        .GetObjForTransfer();
  }
#endif
  return rstl::auto_ptr< IObj >();
}

void CCECharacterFactory::CDummyFactory::BuildAsync(const SObjectTag& tag,
                                                    const CVParamTransfer& params, IObj** out) {
  *out = Build(tag, params).release();
}

void CCECharacterFactory::CDummyFactory::CancelBuild(const SObjectTag&) {}

CCECharacterFactory::CCECharacterFactory(IObjectStore& store,
                                         const TLockedToken< CCECharacterInfo >& charInfo,
                                         const TLockedToken< CCEAnimationSet >& animSet)
: mStore(store)
, mLayoutInfo(store.GetObj(SObjectTag('CINF', charInfo->GetCharLayoutInfoId())))
#if RSTL_RETAIL_CORRUPTION
, mCharInfo(charInfo)
, mAnimSet(animSet)
, mDummyFactory(*this, store)
, mCacheResPool(mDummyFactory)
#else
, mDummyFactory(store)
, mCacheResPool(mDummyFactory)
, mCharInfo(charInfo)
, mAnimSet(animSet)
#endif
{
  const rstl::vector< CAnimation >& animations = charInfo->GetAnimations();
  const CCEAnimationSet::TransitionList& transitions = animSet->GetTransitions();
  const CCEAnimationSet::HalfTransitionList& halfTransitions = animSet->GetHalfTransitions();
  const rstl::rc_ptr< IMetaTrans > defaultTrans = animSet->GetDefaultTransition();
  const rstl::rc_ptr< CAnimationDatabase > animDB(rs_new_line(96) CAnimationDatabase(animations));
  const rstl::rc_ptr< CTransitionDatabase > transDB(rs_new_line(97) CTransitionDatabaseGame(
      transitions, halfTransitions, animSet->GetAdditiveAnimInfoList(), defaultTrans,
      animSet->GetDefaultAdditiveAnimInfo()));
  const rstl::ncrc_ptr< CRandom16 > random(rs_new_line(105) CRandom16(2334));
  const rstl::rc_ptr< IAnimPOIDatabase > poiDB(rs_new_line(108)
                                                   CAnimPOIDatabase(animSet->GetPOIDatabase()));
  mSysContext = rstl::ncrc_ptr< CAnimSysContext >(
      rs_new_line(109) CAnimSysContext(transDB, random, store, poiDB));
  mAnimMgr =
      rstl::ncrc_ptr< CAnimationManager >(rs_new_line(112) CAnimationManager(animDB, *mSysContext));
  mTransMgr =
      rstl::ncrc_ptr< CTransitionManager >(rs_new_line(115) CTransitionManager(*mSysContext));
}

rstl::auto_ptr< CAnimData >
CCECharacterFactory::CreateCharacter(TLockedToken< CCECharacterFactory > factory, bool loop,
                                     int defaultAnim) {
  const CCECharacterInfo* charInfo = *mCharInfo;
  const SObjectTag modelTag(kFactoryOption_SkinnedModel, charInfo->GetModelId());
#if RSTL_RETAIL_CORRUPTION
  TToken< CSkinnedModel > skinnedModel = mCacheResPool.GetObj(modelTag);
#else
  TToken< CSkinnedModel > skinnedModel = mCacheResPool.GetObj(
      modelTag,
      CVParamTransfer(rs_new_line(134) TObjOwnerParam< const CCECharacterInfo* >(charInfo)));
#endif
  rstl::optional_object< TLockedToken< CSkinnedModel > > iceModel;
  return rs_new_line(167) CAnimData(factory, &mStore, charInfo, defaultAnim,
                                    charInfo->GetCharacterIndex(), loop, mLayoutInfo, skinnedModel,
                                    iceModel, mSysContext, mAnimMgr, charInfo->GetAnimatedScale());
}

const CCECharacterInfo& CCECharacterFactory::GetCharacterInfo() const { return **mCharInfo; }

CCECharacterFactory::~CCECharacterFactory() {}
#endif
