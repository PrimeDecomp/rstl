#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimationManager.hpp"

#include "Kyoto/Animation/CAnimationDatabase.hpp"

#include "Kyoto/Animation/IMetaAnim.hpp"

rstl::ncrc_ptr< CAnimTreeNode >
CAnimationManager::GetAnimationTree(uint animIdx, const CMetaAnimTreeBuildOrders& orders) const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return mAnimDB->GetMetaAnim(animIdx)->GetAnimationTree(mSysCtx, orders);
#else
  const rstl::rc_ptr< IMetaAnim >& anim = mAnimDB.NonConstCopy()->GetMetaAnim(animIdx);
  return anim->GetAnimationTree(mSysCtx, orders);
#endif
}

rstl::rc_ptr< IMetaAnim > CAnimationManager::GetMetaAnimation(uint animIdx) const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return mAnimDB->GetMetaAnim(animIdx);
#else
  return mAnimDB.NonConstCopy()->GetMetaAnim(animIdx);
#endif
}
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS

uint CAnimationManager::GetNumMetaAnims() const {
  return mAnimDB.NonConstCopy()->GetNumMetaAnims();
}
#endif
