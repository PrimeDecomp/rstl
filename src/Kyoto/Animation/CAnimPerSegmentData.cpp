#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Math/CQuaternion.hpp"
#include "Kyoto/Streams/CInputStream.hpp"

#include "Kyoto/Math/CVector3f.hpp"
#include "rstl/vector.hpp"

class CAnimPerSegmentData {
public:
  CAnimPerSegmentData(CInputStream& in);

private:
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  CSegId mSegId;
#endif
  rstl::vector< CQuaternion > mRotations;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::vector< CVector3f > mTranslations;
#endif
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

CAnimPerSegmentData::CAnimPerSegmentData(CInputStream& in) : mRotations(in), mTranslations(in) {}
#else

CAnimPerSegmentData::CAnimPerSegmentData(CInputStream& in) : mSegId(in), mRotations(in) {}
#endif
