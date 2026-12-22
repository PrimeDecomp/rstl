#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CMetaAnimPlay.hpp"
#include "Kyoto/Animation/CAllFormatsAnimSource.hpp"
#include "Kyoto/Animation/CAnimSysContext.hpp"
#include "Kyoto/Animation/CAnimTreeAnimReaderContainer.hpp"
#include "Kyoto/IObjectStore.hpp"
#include "Kyoto/CSimplePool.hpp"

#include "Kyoto/Streams/COutputStream.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Animation/CAnimPOIDatabase.hpp"
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
rstl::ncrc_ptr< CAnimTreeNode >
CMetaAnimPlay::VGetAnimationTree(const CAnimSysContext& animSys,
                                 const CMetaAnimTreeBuildOrders& orders) const {
  if (orders.mRecursiveAdvance) {
    return GetAnimationTree(animSys,
                            CMetaAnimTreeBuildOrders::PreAdvanceForAll(*orders.mRecursiveAdvance));
  }

  const SObjectTag tag('ANIM', CAssetId(mPrimitive.GetResourceId()));
  if (!animSys.GetObjectStore().ObjectIsLive(tag)) {
    rs_debugger_printf("Requested animation '%s' is not currently instanced -- LOADING\n",
                       mPrimitive.GetName().data());
  }
  TLockedToken< CAllFormatsAnimSource > anim = animSys.GetObjectStore().GetObj(tag);
  const CAnimPOIData* pAnimPOIData =
      animSys.GetPOIDatabase()->FindPOIDataByAssetId(mPrimitive.GetResourceId());
  RS_VERIFY_THROW(63, pAnimPOIData != NULL, 0,
                  "CMetaAnimPlay::VGetAnimationTree -- NULL Anim POI Data!");
  rstl::ownership_transfer< IAnimReader > reader =
      CAllFormatsAnimSource::GetNewReader(anim, mStartTime, pAnimPOIData);
  return rs_new_line(68) CAnimTreeAnimReaderContainer(reader, mPrimitive);
}
#else

rstl::ncrc_ptr< CAnimTreeNode >
CMetaAnimPlay::VGetAnimationTree(const CAnimSysContext& animSys,
                                 const CMetaAnimTreeBuildOrders& orders) const {
  if (orders.mRecursiveAdvance) {
    return GetAnimationTree(animSys,
                            CMetaAnimTreeBuildOrders::PreAdvanceForAll(*orders.mRecursiveAdvance));
  }

  IObjectStore& pool = animSys.GetSimplePool();
  const SObjectTag tag('ANIM', mPrimitive.GetResourceId());
  TLockedToken< CAllFormatsAnimSource > anim = pool.GetObj(tag);
#if !RSTL_PRIME1
  const int animIdx = mPrimitive.GetAnimDatabaseIndex();
#endif
  rstl::ownership_transfer< IAnimReader > reader =
      CAllFormatsAnimSource::GetNewReader(anim, mStartTime
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
                                          , animSys.GetEventData(animIdx)
#endif
                                          );
  return rs_new CAnimTreeAnimReaderContainer(reader, mPrimitive.GetName()
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
                                             , mPrimitive.GetAnimDatabaseIndex()
#else
                                             , animIdx
#endif
                                             );
}
#endif

void CMetaAnimPlay::GetUniquePrimitives(rstl::set< CPrimitive >& primsOut) const {
  primsOut.insert(mPrimitive);
}

void CMetaAnimPlay::WriteAnimData(COutputStream& out) const {
  mPrimitive.PutTo(out);
  mStartTime.PutTo(out);
}

