#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CTreeUtils.hpp"

#include "Kyoto/Animation/CAnimSysContext.hpp"
#include "Kyoto/Animation/CAnimTreeNode.hpp"
#include "Kyoto/Animation/CMetaTransPhaseTrans.hpp"
#include "Kyoto/Animation/CMetaTransTrans.hpp"
#include "Kyoto/Animation/CTransitionDatabase.hpp"
#include "Kyoto/Animation/IMetaTrans.hpp"
#include "Kyoto/SObjectTag.hpp"

rstl::ncrc_ptr< CAnimTreeNode >
CTreeUtils::GetTransitionTree(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                              const rstl::ncrc_ptr< CAnimTreeNode >& b,
                              const CAnimSysContext& animCtx
#if RSTL_KYOTO_TRANSITION_PHASE_CONVERSION
                              ,
                              const bool convertPhaseTrans
#endif
) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  CAnimTreeEffectiveContribution contribA = a->GetContributionOfHighestInfluence();
  CAnimTreeEffectiveContribution contribB = b->GetContributionOfHighestInfluence();
  const rstl::rc_ptr< IMetaTrans >& trans =
      animCtx.GetTransitionDatabase().NonConstCopy()->GetMetaTrans(
          contribA.GetAnimDatabaseIndex(), contribB.GetAnimDatabaseIndex());
#else
  rstl::rc_ptr< IMetaTrans > trans = GetMetaTrans(a, b, animCtx
#if RSTL_KYOTO_TRANSITION_PHASE_CONVERSION
                                                  ,
                                                  convertPhaseTrans
#endif
  );
#endif
  return trans->GetTransitionTree(a, b, animCtx);
}

#if !RSTL_PRIME1
rstl::rc_ptr< IMetaTrans > CTreeUtils::GetMetaTrans(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                                    const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                                    const CAnimSysContext& animCtx
#if RSTL_KYOTO_TRANSITION_PHASE_CONVERSION
                                                    ,
                                                    const bool convertPhaseTrans
#endif
) {
  CAnimTreeEffectiveContribution contribA = a->GetContributionOfHighestInfluence();
  CAnimTreeEffectiveContribution contribB = b->GetContributionOfHighestInfluence();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::rc_ptr< IMetaTrans > trans = animCtx.GetTransitionDatabase()->GetMetaTrans(
      contribA.GetPrimitive().GetResourceId(), contribB.GetPrimitive().GetResourceId());

#if RSTL_KYOTO_TRANSITION_PHASE_CONVERSION
  if (convertPhaseTrans && trans->GetType() == kMTT_PhaseTrans) {
    const CMetaTransPhaseTrans* phase = static_cast< const CMetaTransPhaseTrans* >(trans.GetPtr());
    if (phase != nullptr) {
      trans.Assign(rs_new_line(89)
                       CMetaTransTrans(phase->GetTransDur(), phase->GetCharacterSpaceBlend(),
                                       phase->GetRunA(), phase->GetFlags(), 0));
    }
  }
#endif

  return trans;
#else
  return animCtx.GetTransitionDatabase().NonConstCopy()->GetMetaTrans(
      contribA.GetAnimDatabaseIndex(), contribB.GetAnimDatabaseIndex());
#endif
}
#endif
