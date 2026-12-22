#ifndef _TSUBANIMTYPETOKEN
#define _TSUBANIMTYPETOKEN

#include "Kyoto/TToken.hpp"

class CAllFormatsAnimSource;

template < typename T >
class TSubAnimTypeToken {
public:
  explicit TSubAnimTypeToken(const TLockedToken< CAllFormatsAnimSource >& token);
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  const T* const& GetSource() const { return mSource; }
#endif
  const T* operator->() const { return mSource; }
  const T& operator*() const { return *mSource; }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  operator const CToken&() const { return mToken; }
#endif

private:
  // Source-format selection and construction belong to CAllFormatsAnimSource.
  TLockedToken< CAllFormatsAnimSource > mToken;
  const T* mSource;
};

#endif // _TSUBANIMTYPETOKEN
