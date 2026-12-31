#ifndef _CBOOLPOINODE
#define _CBOOLPOINODE
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CPOINode.hpp"
#include "rstl/static_assert.hpp"

class CBoolPOINode : public CPOINode {
public:
  CBoolPOINode(
#if RSTL_PRIME1
      const rstl::string name = "",
#else
      uint name = -1,
#endif
      RSTL_PRIME1_CONST EPOIType type = kPT_EmptyBool, const CCharAnimTime& time = CCharAnimTime(),
      RSTL_PRIME1_CONST int index = -1, RSTL_PRIME1_CONST bool unique = false,
      RSTL_PRIME1_CONST float weight = 1.f, RSTL_PRIME1_CONST int charIdx = -1,
      RSTL_PRIME1_CONST int flags = 0,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      int unk2C = CPOINode::skDefaultUnk2C, const CSegId& segId = CSegId(),
#endif
      RSTL_PRIME1_CONST bool value = false)
  : CPOINode(name, type, time,
#if RSTL_RETAIL_CORRUPTION
             0,
#endif
             index, unique, weight, charIdx, flags
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
             ,
             unk2C, segId
#endif
             )
  , mVal(value) {
  }

  CBoolPOINode(CInputStream& in);
  static CBoolPOINode CopyNodeMinusStartTime(const CBoolPOINode& node,
                                             const CCharAnimTime& startTime);
  RSTL_PRIME1_CONST bool GetValue() const { return mVal; }

private:
  bool mVal;
};
CHECK_CHILD_SIZEOF(CBoolPOINode, CPOINode, 0x4)

#endif // _CBOOLPOINODE
