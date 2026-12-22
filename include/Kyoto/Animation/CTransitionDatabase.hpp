#ifndef _CTRANSITIONDATABASE
#define _CTRANSITIONDATABASE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/TToken.hpp"
#include "rstl/optional_object.hpp"
#endif
#include "rstl/rc_ptr.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/CAssetId.hpp"
#endif

class IMetaTrans;
class CAdditiveAnimationInfo;

class CTransitionDatabase {
public:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  virtual ~CTransitionDatabase() {}
  virtual const rstl::rc_ptr< IMetaTrans >& GetMetaTrans(const CAssetId& from,
                                                         const CAssetId& to) const = 0;
  // Guessed name. CTransitionDatabaseGame answers true when neither a transition nor a half
  // transition covers the pair, i.e. when GetMetaTrans would return the default.
  virtual bool UsesDefaultTransition(const CAssetId& from, const CAssetId& to) const = 0;
  // Guessed name, after Metaforce's CCharacterFactory::FindAdditiveInfo, which this lookup
  // replaces; CAnimData passes the result to CAdditiveAnimPlayback.
  virtual const CAdditiveAnimationInfo& FindAdditiveInfo(const CAssetId& anim) const = 0;
#else
#if !RSTL_PRIME1
  RSTL_TRILOGY_VIRTUAL ~CTransitionDatabase() {}
#endif

  virtual const rstl::rc_ptr< IMetaTrans >& GetMetaTrans(uint from, uint to) const = 0;

  explicit CTransitionDatabase(const rstl::optional_object< TToken< CTransitionDatabase > >& token =
                                   rstl::optional_object_null())
  : mToken(token) {}
#if RSTL_PRIME1
  ~CTransitionDatabase() {}
#endif

private:
  rstl::optional_object< TToken< CTransitionDatabase > > mToken;
#endif
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CTransitionDatabase, 0x4)
#else
DECLARE_FULL_SIZE_FOR(CTransitionDatabase, 0x10)
CHECK_SIZEOF(CTransitionDatabase, CTransitionDatabase_FULL_SIZE)
#endif

#endif // _CTRANSITIONDATABASE
