#include "Kyoto/Animation/CAssetPOINode.hpp"

#include "Kyoto/Streams/CInputStream.hpp"

const uchar CAssetPOINode::skDefaultFlag = 0;

CAssetPOINode::CAssetPOINode(CInputStream& in)
: CPOINode(in)
, mFlag(in.ReadUint8())
, mEventType(in.ReadInt32())
#if !RSTL_RETAIL_CORRUPTION
, mEventValue(in.ReadInt32())
, mAsset(in.Get< CAssetId >())
#endif
{}

CAssetPOINode CAssetPOINode::CopyNodeMinusStartTime(const CAssetPOINode& node,
                                                    const CCharAnimTime& startTime) {
  return CAssetPOINode(node.GetNameHash(), node.GetPoiType(), node.GetTime() - startTime,
#if RSTL_RETAIL_CORRUPTION
                       node.GetDuration(),
#endif
                       node.GetIndex(), node.GetSaveState(), node.GetWeight(),
                       node.GetCharacterIndex(), node.GetFlags(), node.GetUnk2C(), node.GetSegId(),
#if RSTL_RETAIL_CORRUPTION
                       node.GetOffset(), node.GetEventType());
#else
                       node.GetEventType(), node.GetEventValue(), node.GetAssetId());
#endif
}
