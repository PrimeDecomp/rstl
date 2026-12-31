#include "rstl/RstlVersions.h"

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CAssetSoundPOINode.hpp"

#include "Kyoto/Audio/CSoundEvaluator.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

CAssetSoundPOINode::CAssetSoundPOINode(uint nameHash, EPOIType type, const CCharAnimTime& time,
#if RSTL_RETAIL_CORRUPTION
                                       int duration,
#endif
                                       int index, const bool unique, float weight, int charIdx,
                                       int flags, int unk2C, const CSegId& segId,
#if RSTL_RETAIL_CORRUPTION
                                       const CVector3f& offset,
#endif
                                       CAssetId soundAsset, float valueA, float valueB,
                                       const rstl::rc_ptr< CSoundEvaluator >& evaluatorA,
                                       const rstl::rc_ptr< CSoundEvaluator >& evaluatorB)
: CPOINode(nameHash, type, time,
#if RSTL_RETAIL_CORRUPTION
           duration,
#endif
           index, unique, weight, charIdx, flags, unk2C, segId
#if RSTL_RETAIL_CORRUPTION
           , offset)
#else
           )
, mFlag(false)
#endif
, mSoundAsset(soundAsset)
, mValueA(valueA)
, mValueB(valueB)
, mEvaluatorA(evaluatorA)
, mEvaluatorB(evaluatorB) {}

// The prototype stream constructor leaves mFlag untouched.
CAssetSoundPOINode::CAssetSoundPOINode(CInputStream& in)
: CPOINode(in)
, mSoundAsset(in.Get< CAssetId >())
, mValueA(in.ReadFloat())
, mValueB(in.ReadFloat())
, mEvaluatorA(CSoundEvaluatorFactory::GetSoundEvaluator(in))
, mEvaluatorB(CSoundEvaluatorFactory::GetSoundEvaluator(in)) {}

CAssetSoundPOINode::~CAssetSoundPOINode() {}

CAssetSoundPOINode CAssetSoundPOINode::CopyNodeMinusStartTime(const CAssetSoundPOINode& node,
                                                              const CCharAnimTime& startTime) {
  return CAssetSoundPOINode(node.GetNameHash(), node.GetPoiType(), node.GetTime() - startTime,
#if RSTL_RETAIL_CORRUPTION
                            node.GetDuration(),
#endif
                            node.GetIndex(), node.GetSaveState(), node.GetWeight(),
                            node.GetCharacterIndex(), node.GetFlags(), node.GetUnk2C(),
                            node.GetSegId(),
#if RSTL_RETAIL_CORRUPTION
                            node.GetOffset(),
#endif
                            node.GetSoundAsset(), node.GetValueA(),
                            node.GetValueB(), node.mEvaluatorA, node.mEvaluatorB);
}
#endif
