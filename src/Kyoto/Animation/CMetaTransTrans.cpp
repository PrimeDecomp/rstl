#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CMetaTransTrans.hpp"
#include "Kyoto/Animation/CAnimTreeTransition.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/COutputStream.hpp"

CMetaTransTrans::CMetaTransTrans(CInputStream& in
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                                 ,
                                 int type
#endif
                                 )
#if RSTL_RETAIL_CORRUPTION
: x4_(in.ReadLong())
, mTransDur(in.Get< CCharAnimTime >())
#else
: mTransDur(in.Get< CCharAnimTime >())
#endif
, mCharacterSpaceBlend(in.ReadBool())
, mRunA(in.ReadBool())
#if RSTL_RETAIL_CORRUPTION
, mLoopA(in.ReadBool())
#endif
, mFlags(in.ReadLong())
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mBlendCurve(type == kMTT_Trans ? in.ReadInt8() : 0)
#endif
{
}

rstl::ncrc_ptr< CAnimTreeNode >
CMetaTransTrans::VGetTransitionTree(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                    const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                    const CAnimSysContext& animSys) const {
  return rs_new_line(54) CAnimTreeTransition(
      mCharacterSpaceBlend, a, b, mTransDur,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      mBlendCurve,
#endif
      mRunA,
#if RSTL_RETAIL_CORRUPTION
      mLoopA,
#endif
      mFlags, CAnimTreeTransition::CreatePrimitiveName(a, b, mTransDur.GetSeconds()));
}

void CMetaTransTrans::WriteTransData(COutputStream& out) const {
#if RSTL_RETAIL_CORRUPTION
  out.WriteLong(x4_);
#endif
  mTransDur.PutTo(out);
  out.WriteChar(mCharacterSpaceBlend ? 1 : 0);
  out.WriteChar(mRunA ? 1 : 0);
#if RSTL_RETAIL_CORRUPTION
  out.WriteChar(mLoopA ? 1 : 0);
#endif
  out.WriteLong(mFlags);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  out.WriteChar(mBlendCurve);
#endif
}

