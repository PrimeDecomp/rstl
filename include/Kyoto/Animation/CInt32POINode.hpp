#ifndef _CINT32POINODE
#define _CINT32POINODE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CPOINode.hpp"
#include "rstl/string.hpp"

class CInt32POINode : public CPOINode {
public:
  CInt32POINode(
#if RSTL_PRIME1
      const rstl::string name = rstl::string_l(""),
#else
      uint name = -1,
#endif
      RSTL_PRIME1_CONST EPOIType type = kPT_EmptyInt32, const CCharAnimTime& time = CCharAnimTime(),
      RSTL_PRIME1_CONST int index = -1, RSTL_PRIME1_CONST bool unique = false,
      RSTL_PRIME1_CONST float weight = 1.f, RSTL_PRIME1_CONST int charIdx = -1,
      RSTL_PRIME1_CONST int flags = 0,
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      int unk2C = CPOINode::skDefaultUnk2C, const CSegId& segId = CSegId(),
#endif
      RSTL_PRIME1_CONST int value = 0
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
      ,
      const rstl::string& locatorName = rstl::string_l("root")
#endif
          )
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
  , mVal(value)
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  , mLctrName(locatorName)
#endif
  {
  }

  explicit CInt32POINode(CInputStream& in);

  static CInt32POINode CopyNodeMinusStartTime(const CInt32POINode& node,
                                              const CCharAnimTime& startTime);

  int GetValue() const { return mVal; }
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  const rstl::string& GetLocatorName() const { return mLctrName; }
#endif

private:
  int mVal;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::string mLctrName;
#endif
};
CHECK_CHILD_SIZEOF(CInt32POINode, CPOINode, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x4 : 0x14)

#endif // _CINT32POINODE
