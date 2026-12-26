#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CMetaAnimPlay.hpp"
#include "Kyoto/Animation/CAllFormatsAnimSource.hpp"
#include "Kyoto/Animation/CAnimSysContext.hpp"
#include "Kyoto/Animation/CAnimTreeAnimReaderContainer.hpp"
#include "Kyoto/IObjectStore.hpp"
#include "Kyoto/CSimplePool.hpp"

#include "Kyoto/Streams/COutputStream.hpp"
rstl::ncrc_ptr< CAnimTreeNode >
CMetaAnimPlay::VGetAnimationTree(const CAnimSysContext& animSys,
                                 const CMetaAnimTreeBuildOrders& orders) const {
  if (orders.mRecursiveAdvance) {
    return GetAnimationTree(animSys,
                            CMetaAnimTreeBuildOrders::PreAdvanceForAll(*orders.mRecursiveAdvance));
  }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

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
#else

#if RSTL_PRIME1 && RSTL_VERSION < RSTL_R3IJ
  IObjectStore& pool = animSys.GetSimplePool();
#endif
  const SObjectTag tag('ANIM', mPrimitive.GetResourceId());
  TLockedToken< CAllFormatsAnimSource > anim =
#if RSTL_PRIME1 && RSTL_VERSION < RSTL_R3IJ
      pool
#else
      animSys.GetSimplePool()
#endif
          .GetObj(tag);
  const int animIdx = mPrimitive.GetAnimDatabaseIndex();
  rstl::ownership_transfer< IAnimReader > reader = CAllFormatsAnimSource::GetNewReader(
      anim, mStartTime IF_NOT_RSTL_PRIME1(, animSys.GetEventData(animIdx)));
  return rs_new CAnimTreeAnimReaderContainer(reader, mPrimitive.GetName()
#if RSTL_PRIME1
                                             , mPrimitive.GetAnimDatabaseIndex()
#else
                                             , animIdx
#endif
                                             );
#endif
}

void CMetaAnimPlay::GetUniquePrimitives(rstl::set< CPrimitive >& primsOut) const {
  primsOut.insert(mPrimitive);
}

void CMetaAnimPlay::WriteAnimData(COutputStream& out) const {
  mPrimitive.PutTo(out);
  mStartTime.PutTo(out);
}

