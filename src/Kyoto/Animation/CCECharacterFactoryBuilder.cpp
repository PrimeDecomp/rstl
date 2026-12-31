#define RS_TTOKEN_FILE "TToken.H"

#include "rstl/RstlVersions.h"

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CCECharacterFactoryBuilder.hpp"

#include "Corruption/MetroidPrime/CAnimRes.hpp"
#include "Kyoto/Animation/CCEAnimationSet.hpp"
#include "Kyoto/Animation/CCECharacterInfo.hpp"
#include "Kyoto/CFactoryMgr.hpp"
#include "Kyoto/CVParamTransfer.hpp"

inline CCECharacterFactoryBuilder::CDummyFactory::~CDummyFactory() {}

#if !RSTL_RETAIL_CORRUPTION
const SObjectTag*
CCECharacterFactoryBuilder::CDummyFactory::GetResourceIdByName(const char*) const {
  return nullptr;
}

bool CCECharacterFactoryBuilder::CDummyFactory::CanBuild(const SObjectTag&) { return true; }
#endif

CCECharacterFactoryBuilder::CDummyFactory::CDummyFactory(IObjectStore& store) : mStore(&store) {}

rstl::auto_ptr< IObj >
CCECharacterFactoryBuilder::CDummyFactory::Build(const SObjectTag& tag,
                                                 const CVParamTransfer& params) {
  CAssetId id = tag.GetId();
  TToken< CCECharacterInfo > charInfo = mStore->GetObj(SObjectTag('CHAR', id));
  TToken< CCEAnimationSet > animSet = mStore->GetObj(SObjectTag('SAND', charInfo->GetAnimSetId()));
  return CFactoryFnReturn(rs_new_line(38) CCECharacterFactory(
                              *mStore, TLockedToken< CCECharacterInfo >(charInfo),
                              TLockedToken< CCEAnimationSet >(animSet)))
      .GetObjForTransfer();
}

void CCECharacterFactoryBuilder::CDummyFactory::BuildAsync(const SObjectTag& tag,
                                                           const CVParamTransfer& params,
                                                           IObj** out) {
  *out = Build(tag, params).release();
}

void CCECharacterFactoryBuilder::CDummyFactory::CancelBuild(const SObjectTag&) {}

CCECharacterFactoryBuilder::CCECharacterFactoryBuilder(IObjectStore& store)
: mDummyFactory(store), mDummyStore(mDummyFactory) {}

CCECharacterFactoryBuilder::~CCECharacterFactoryBuilder() {}

TToken< CCECharacterFactory > CCECharacterFactoryBuilder::GetFactory(const CAnimRes& res) {
#if RSTL_RETAIL_CORRUPTION
  return mDummyStore.GetObj(SObjectTag('CHAR', res.GetId()));
#else
  return mDummyStore.GetObj(SObjectTag('CHAR', res.GetId()), CVParamTransfer::Null());
#endif
}
#endif
