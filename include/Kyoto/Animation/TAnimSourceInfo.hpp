#ifndef _TANIMSOURCEINFO
#define _TANIMSOURCEINFO

#include "Kyoto/Animation/IAnimSourceInfo.hpp"
#include "Kyoto/Animation/TSubAnimTypeToken.hpp"

template < typename T >
class TAnimSourceInfo : public IAnimSourceInfo {
public:
  explicit TAnimSourceInfo(const TSubAnimTypeToken< T >& source) : mSource(source) {}

#if RSTL_PRIME1
  bool HasPOIData() const override { return mSource->HasPOIData(); }
  CCharAnimTime GetAnimationDuration() const override { return mSource->GetAnimationDuration(); }
  const rstl::vector< CSoundPOINode >& GetSoundPOIStream() const override {
    return mSource->GetSoundPOIStream();
  }
  const rstl::vector< CParticlePOINode >& GetParticlePOIStream() const override {
    return mSource->GetParticlePOIStream();
  }
  const rstl::vector< CInt32POINode >& GetInt32POIStream() const override {
    return mSource->GetInt32POIStream();
  }
  const rstl::vector< CBoolPOINode >& GetBoolPOIStream() const override {
    return mSource->GetBoolPOIStream();
  }
#else
  CCharAnimTime GetAnimationDuration() const override { return mSource->GetAnimationDuration(); }
  bool HasScaleData() const override { return mSource->HasScaleData(); }
#endif

private:
  TSubAnimTypeToken< T > mSource;
};

#endif // _TANIMSOURCEINFO
