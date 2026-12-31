#ifndef _CASSETPOINODE
#define _CASSETPOINODE

#include "rstl/RstlVersions.h"

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Animation/CPOINode.hpp"
#include "Kyoto/SObjectTag.hpp"

// Guessed name
class CAssetPOINode : public CPOINode {
public:
  static const uchar skDefaultFlag; // Guessed name

  CAssetPOINode(uint nameHash = -1, EPOIType type = kPT_EmptyInt32,
                const CCharAnimTime& time = CCharAnimTime(),
#if RSTL_RETAIL_CORRUPTION
                int duration = 0,
#endif
                int index = -1,
                const bool unique = false, float weight = 1.f, int charIdx = -1, int flags = 0,
                int unk2C = CPOINode::skDefaultUnk2C, const CSegId& segId = CSegId(),
#if RSTL_RETAIL_CORRUPTION
                const CVector3f& offset = CVector3f::Zero(), int eventType = -1)
#else
                int eventType = -1, int eventValue = -1, CAssetId asset = kInvalidAssetId)
#endif
  : CPOINode(nameHash, type, time,
#if RSTL_RETAIL_CORRUPTION
             duration,
#endif
             index, unique, weight, charIdx, flags, unk2C, segId
#if RSTL_RETAIL_CORRUPTION
             , offset
#endif
             )
  , mFlag(skDefaultFlag)
  , mEventType(eventType)
#if !RSTL_RETAIL_CORRUPTION
  , mEventValue(eventValue)
  , mAsset(asset)
#endif
  {}
  CAssetPOINode(CInputStream& in);
  ~CAssetPOINode() override {}

  int GetEventType() const { return mEventType; }
#if !RSTL_RETAIL_CORRUPTION
  int GetEventValue() const { return mEventValue; }
  CAssetId GetAssetId() const { return mAsset; }
#endif

  static CAssetPOINode CopyNodeMinusStartTime(const CAssetPOINode& node,
                                              const CCharAnimTime& startTime);

private:
  uchar mFlag;     // Guessed name
  int mEventType;  // Guessed name
#if !RSTL_RETAIL_CORRUPTION
  int mEventValue; // Guessed name
  CAssetId mAsset; // Guessed name
#endif
};
CHECK_SIZEOF(CAssetPOINode, RSTL_RETAIL_CORRUPTION ? 0x50 : 0x48)
#endif

#endif // _CASSETPOINODE
