#ifndef _CBOOLPOINODE
#define _CBOOLPOINODE
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CPOINode.hpp"
#include "rstl/static_assert.hpp"

class CBoolPOINode : public CPOINode {
public:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CBoolPOINode(uint nameHash = -1, EPOIType type = kPT_EmptyBool,
               const CCharAnimTime& time = CCharAnimTime(), int index = -1, bool unique = false,
               float weight = 1.f, int charIdx = -1, int flags = 0,
               int unk2C = CPOINode::skDefaultUnk2C, const CSegId& segId = CSegId(),
               bool value = false)
  : CPOINode(nameHash, type, time, index, unique, weight, charIdx, flags, unk2C, segId)
  , mVal(value) {}
#else
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  CBoolPOINode(const rstl::string name = ""
#else
  CBoolPOINode(uint name = -1
#endif
               , RSTL_PRIME1_CONST EPOIType type = kPT_EmptyBool,
               const CCharAnimTime& time = CCharAnimTime(), RSTL_PRIME1_CONST int index = -1,
               RSTL_PRIME1_CONST bool unique = false, RSTL_PRIME1_CONST float weight = 1.f,
               RSTL_PRIME1_CONST int charIdx = -1, RSTL_PRIME1_CONST int flags = 0,
               RSTL_PRIME1_CONST bool value = false)
  : CPOINode(name, type, time, index, unique, weight, charIdx, flags), mVal(value) {}
#endif

  CBoolPOINode(CInputStream& in);
  static CBoolPOINode CopyNodeMinusStartTime(const CBoolPOINode& node,
                                             const CCharAnimTime& startTime);
  RSTL_PRIME1_CONST bool GetValue() const { return mVal; }

private:
  bool mVal;
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CBoolPOINode, 0x38)
#endif

#endif // _CBOOLPOINODE
