#ifndef _CMETATRANSPHASETRANS
#define _CMETATRANSPHASETRANS
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Animation/IMetaTrans.hpp"

class CMetaTransPhaseTrans : public IMetaTrans {
public:
  explicit CMetaTransPhaseTrans(CInputStream& in);
  // IMetaTrans
  EMetaTransType GetType() const override { return kMTT_PhaseTrans; }

  rstl::ncrc_ptr< CAnimTreeNode > VGetTransitionTree(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                                     const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                                     const CAnimSysContext& animSys) const override;

  void WriteTransData(COutputStream&) const override;
  const CCharAnimTime& GetTransDur() const { return mTransDur; }
  bool GetCharacterSpaceBlend() const { return mCharacterSpaceBlend; }
  const bool GetRunA() const { return mRunA; }
  uint GetFlags() const { return mFlags; }

private:
#if RSTL_RETAIL_CORRUPTION
  uint x4_;
#endif
  CCharAnimTime mTransDur;
  bool mCharacterSpaceBlend;

  bool mRunA;
#if RSTL_RETAIL_CORRUPTION
  bool mLoopA;
#endif
  uint mFlags;
};
CHECK_SIZEOF(CMetaTransPhaseTrans, RSTL_RETAIL_CORRUPTION ? 0x18 : 0x14)

#endif // _CMETATRANSPHASETRANS
