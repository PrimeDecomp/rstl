#ifndef _CSPAWNSYSTEMKEYFRAMEDATA
#define _CSPAWNSYSTEMKEYFRAMEDATA
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/types.h"

#include "Kyoto/CToken.hpp"
#include "Kyoto/SObjectTag.hpp"

#include "rstl/optional_object.hpp"
#include "rstl/pair.hpp"
#include "rstl/vector.hpp"

class CInputStream;

class CSimplePool;
class CSpawnSystemKeyframeData {
public:
  class CSpawnSystemKeyframeInfo {
  public:
    CSpawnSystemKeyframeInfo(CInputStream& in);
    ~CSpawnSystemKeyframeInfo() {
      if (mToken) {
        CToken& token = *mToken;
        token.Unlock();
      }
    }
    void LoadToken(CSimplePool* pool);
    rstl::optional_object< CToken > GetToken() const { return mToken; }
#if !RSTL_PRIME1
    uint GetType() const { return mType; }
#endif

  private:
    CAssetId mId;
    uint mType;
    uint x8_;
    uint xc_;

    rstl::optional_object< CToken > mToken;
  };

  CSpawnSystemKeyframeData(CInputStream& in);
#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
  // Guessed signature; stripped from the link.
  CSpawnSystemKeyframeData(const CSpawnSystemKeyframeData& other);
#endif
  ~CSpawnSystemKeyframeData();

  void LoadAllSpawnedSystemTokens(CSimplePool* pool);
  rstl::vector< CSpawnSystemKeyframeInfo >& GetSpawnedSystemsAtFrame(uint frame);
#if !RSTL_PRIME1
  uint GetEndFrame() const { return mEndFrame; }
#endif

private:
  int x0_;
  int x4_;
  int mEndFrame;
  int xc_;
  rstl::vector< rstl::pair< uint, rstl::vector< CSpawnSystemKeyframeInfo > > > mFrames;
};
#if !RSTL_PRIME1
CHECK_SIZEOF(CSpawnSystemKeyframeData, 0x20)
NESTED_CHECK_SIZEOF(CSpawnSystemKeyframeData, CSpawnSystemKeyframeInfo,
                    RSTL_KYOTO_ASSET_ID_CLASS ? 0x20 : 0x1c)
#endif

namespace rstl {
RSTL_DECLARE_CONST_ITEM_DESTRUCTION(CSpawnSystemKeyframeData::CSpawnSystemKeyframeInfo)
}

inline CSpawnSystemKeyframeData::~CSpawnSystemKeyframeData() {}

#endif // _CSPAWNSYSTEMKEYFRAMEDATA
