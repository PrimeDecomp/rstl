#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CInt32POINode.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
CInt32POINode::CInt32POINode(CInputStream& in)
: CPOINode(in)
#if RSTL_PRIME1
, mVal(in.ReadLong())
#else
, mVal(in.Get< int >())
#endif
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
, mLctrName(in)
#endif
{
}

CInt32POINode CInt32POINode::CopyNodeMinusStartTime(const CInt32POINode& node,
                                                    const CCharAnimTime& startTime) {
  return CInt32POINode(
#if RSTL_PRIME1
      node.GetString(),
#else
      node.GetNameHash(),
#endif
      node.GetPoiType(), node.GetTime() - startTime, node.GetIndex(), node.GetSaveState(),
      node.GetWeight(), node.GetCharacterIndex(), node.GetFlags(),
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      node.GetUnk2C(), node.GetSegId(),
#endif
      node.GetValue()
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
          ,
      node.GetLocatorName()
#endif
  );
}

