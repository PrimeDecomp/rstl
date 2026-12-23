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
: mTransDur(CCharAnimTime(in))
, mCharacterSpaceBlend(in.ReadBool())
, mRunA(in.ReadBool())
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
      mRunA, mFlags, CAnimTreeTransition::CreatePrimitiveName(a, b, mTransDur.GetSeconds()));
}

void CMetaTransTrans::WriteTransData(COutputStream& out) const {
  mTransDur.PutTo(out);
  out.WriteChar(bool(mCharacterSpaceBlend));
  out.WriteChar(bool(mRunA));
  out.WriteLong(mFlags);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  out.WriteChar(mBlendCurve);
#endif
}

