#ifndef _CMETATRANSSNAP
#define _CMETATRANSSNAP
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/IMetaTrans.hpp"

class CMetaTransSnap : public IMetaTrans {
public:
  // IMetaTrans
#if !RSTL_ECHOES
  EMetaTransType GetType() const override { return kMTT_Snap; }
#else
  EMetaTransType GetType() const override;
#endif

  rstl::ncrc_ptr< CAnimTreeNode > VGetTransitionTree(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                                     const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                                     const CAnimSysContext& animSys) const override;

  void WriteTransData(COutputStream&) const override;
};

CHECK_SIZEOF(CMetaTransSnap, 0x4)

#endif // _CMETATRANSSNAP
