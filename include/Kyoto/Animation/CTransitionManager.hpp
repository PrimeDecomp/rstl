#ifndef _CTRANSITIONMANAGER
#define _CTRANSITIONMANAGER

#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimSysContext.hpp"
#include "Kyoto/Animation/CAnimTreeNode.hpp"

class IMetaTrans;

class CTransitionManager {
public:
  explicit CTransitionManager(const CAnimSysContext& context);

  // Guessed name, corresponding to CTreeUtils::GetMetaTrans.
  rstl::rc_ptr< IMetaTrans > GetMetaTrans(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                          const rstl::ncrc_ptr< CAnimTreeNode >& b) const;
  rstl::ncrc_ptr< CAnimTreeNode > GetTransitionTree(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                                    const rstl::ncrc_ptr< CAnimTreeNode >& b) const;

private:
  CAnimSysContext mContext;
};
CHECK_SIZEOF(CTransitionManager, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x1c : RSTL_PRIME1 ? 0x10 : 0x18)

#if !RSTL_PRIME1
// FIXME: Combined with CAnimationManager, it's not being inlined correctly in Prime 1
inline CTransitionManager::CTransitionManager(const CAnimSysContext& context) : mContext(context) {}
#endif

#endif // _CTRANSITIONMANAGER
