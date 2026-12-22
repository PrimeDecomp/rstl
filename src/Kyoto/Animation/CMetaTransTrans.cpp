#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CMetaTransTrans.hpp"
#include "Kyoto/Animation/CAnimTreeTransition.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/COutputStream.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CMetaTransTrans::CMetaTransTrans(CInputStream& in, int type)
: mTransDur(CCharAnimTime(in))
, mCharacterSpaceBlend(in.ReadBool())
, mRunA(in.ReadBool())
, mFlags(in.ReadInt32())
, mBlendCurve(type == kMTT_Trans ? in.ReadInt8() : 0) {}
#else

CMetaTransTrans::CMetaTransTrans(CInputStream& in)
: mTransDur(CCharAnimTime(in))
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
, xc_(in.ReadBool())
#else
, mCharacterSpaceBlend(in.ReadBool())
#endif
, mRunA(in.ReadBool())
, mFlags(
      in.ReadLong()
      ) {}
#endif

rstl::ncrc_ptr< CAnimTreeNode >
CMetaTransTrans::VGetTransitionTree(const rstl::ncrc_ptr< CAnimTreeNode >& a,
                                    const rstl::ncrc_ptr< CAnimTreeNode >& b,
                                    const CAnimSysContext& animSys) const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return rs_new_line(54)
      CAnimTreeTransition(mCharacterSpaceBlend, a, b, mTransDur, mBlendCurve, mRunA, mFlags,
                          CAnimTreeTransition::CreatePrimitiveName(a, b, mTransDur.GetSeconds()));
#else
  return rs_new CAnimTreeTransition(
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
      xc_,
#else
      mCharacterSpaceBlend,
#endif
      a, b, mTransDur, mRunA, mFlags,
      CAnimTreeTransition::CreatePrimitiveName(a, b, mTransDur.GetSeconds()));
#endif
}

void CMetaTransTrans::WriteTransData(COutputStream& out) const {
  mTransDur.PutTo(out);
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  out.WriteChar(bool(xc_));
#else
  out.WriteChar(bool(mCharacterSpaceBlend));
#endif
  out.WriteChar(bool(mRunA));
  out.WriteLong(mFlags);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  out.WriteChar(mBlendCurve);
#endif
}

