#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CPOINode.hpp"

#include "Kyoto/CCrc32.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "rstl/string.hpp"
#if !RSTL_PRIME1
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
const ushort CPOINode::skExtendedVersion = 1;
#endif
const uint CPOINode::skInvalidNameHash = uint(-1);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
const int CPOINode::skDefaultUnk2C = -1;
#endif

static uint ReadNameHash(ushort version, CInputStream& in) {
  if (version >= (RSTL_RETAIL_CORRUPTION ? 5 : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 4 : 3)) {
    // Skip the stored name; the hash follows it.
    while (in.ReadUint8()) {
    }
    return in.ReadInt32();
  }
  rstl::string name(in);
  return CPOINode::GetHashForString(name.data());
}
#endif

CPOINode::CPOINode(TPOINameParam name, const EPOIType type, const CCharAnimTime& time,
#if RSTL_RETAIL_CORRUPTION
                   int duration,
#endif
                   const int index, const bool unique, const float weight, const int charIdx,
                   const int flags
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
                   ,
                   const int unk2C, const CSegId& segId
#endif
#if RSTL_RETAIL_CORRUPTION
                   , const CVector3f& offset
#endif
                   )
: mVersion(RSTL_RETAIL_CORRUPTION ? 4
           : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 3
           : RSTL_PRIME1                   ? 1
                                           : 2)
, mName(name)
, mType(type)
, mTime(time)
#if RSTL_RETAIL_CORRUPTION
, mDuration(duration)
#endif
, mIndex(index)
, mUnique(unique)
, mWeight(weight)
, mCharIdx(charIdx)
, mFlags(flags)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mUnk2C(unk2C)
, mSegId(segId)
#endif
#if RSTL_RETAIL_CORRUPTION
, mOffset(offset)
, x44_(0.f)
#endif
{
}

CPOINode::CPOINode(CInputStream& in)
: mVersion(in.Get< ushort >())
#if RSTL_PRIME1
, mName(in)
#else
, mName(ReadNameHash(mVersion, in))
#endif
, mType(in.Get< ushort >())
, mTime(in)
#if RSTL_RETAIL_CORRUPTION
, mDuration(in.Get< int >())
#endif
, mIndex(in.Get< int >())
, mUnique(in.Get< bool >())
, mWeight(in.Get< float >())
, mCharIdx(in.Get< int >())
, mFlags(in.Get< int >())
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mUnk2C(in.Get< int >())
, mSegId(in)
#endif
#if RSTL_RETAIL_CORRUPTION
, mOffset(CVector3f::Zero())
, x44_(0.f)
#endif
{
#if RSTL_RETAIL_CORRUPTION
  if (mVersion >= 4) {
    mOffset = CVector3f(in);
  }
#endif
}
#if RSTL_PRIME1
bool CPOINode::operator>(const CPOINode& other) const { return mTime > other.mTime; }

bool CPOINode::operator<(const CPOINode& other) const { return mTime < other.mTime; }
#else
uint CPOINode::GetHashForString(const char* str) { return CCRC32::CalculateString(str, -1); }
#endif

int CPOINode::compare(const void* a, const void* b) {
  const CPOINode& aNode = *static_cast< const CPOINode* >(a);
  const CPOINode& bNode = *static_cast< const CPOINode* >(b);
  return aNode > bNode ? 1 : aNode < bNode ? -1 : 0;
}

