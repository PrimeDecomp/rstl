#ifndef _CANIMSYSCONTEXT
#define _CANIMSYSCONTEXT
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimPOIDatabase.hpp"
#if RSTL_ECHOES
#include "Kyoto/Animation/CCEAnimationSet.hpp"
#endif
#include "Kyoto/Animation/CTransitionDatabase.hpp"
#include "Kyoto/CRandom16.hpp"
#include "Kyoto/TToken.hpp"

#include "rstl/rc_ptr.hpp"
#include "rstl/types.h"

class CTransitionDatabase;
class CSimplePool;
class IObjectStore;

class CAnimSysContext {
public:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CAnimSysContext(const rstl::rc_ptr< CTransitionDatabase >& transDb,
                  const rstl::ncrc_ptr< CRandom16 >& random, IObjectStore& store,
                  const rstl::rc_ptr< IAnimPOIDatabase >& poiDb);
  const rstl::rc_ptr< IAnimPOIDatabase >& GetPOIDatabase() const; // Guessed name
  IObjectStore& GetObjectStore() const;                           // Guessed name
  CRandom16& GetRandomNumberGenerator() const;
  const rstl::rc_ptr< CTransitionDatabase >& GetTransitionDatabase() const;
#else
#if RSTL_PRIME1
  CAnimSysContext(const TToken< CTransitionDatabase >& transDb,
                  const rstl::ncrc_ptr< CRandom16 >& random, CSimplePool& store)
  : mTransDb(transDb), mRandom(random), mStore(store) {}
#else
  CAnimSysContext(const TToken< CTransitionDatabase >& transDb,
                  const rstl::ncrc_ptr< CRandom16 >& random, CSimplePool& store,
                  const CCEAnimationSet::EventSetList& eventSets)
  : mTransDb(transDb), mRandom(random), mStore(store), mEventSets(eventSets) {}

  const CAnimPOIData* GetEventData(int animIdx) const {
    return &mEventSets[animIdx];
  } // Guessed name.
#endif

  const TToken< CTransitionDatabase >& GetTransitionDatabase() const { return mTransDb; }
  CSimplePool& GetSimplePool() const { return mStore; }
  CRandom16& GetRandomNumberGenerator() const { return *mRandom; }
  CRandom16* Random() { return mRandom.GetPtr(); }
  const CRandom16* GetRandom() const { return mRandom.GetPtr(); }
#endif

private:
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::ncrc_ptr< CTransitionDatabase > mTransDb;
  rstl::ncrc_ptr< CRandom16 > mRandom;
  IObjectStore& mStore;
  rstl::ncrc_ptr< IAnimPOIDatabase > mPOIDatabase;
#else
  TToken< CTransitionDatabase > mTransDb;
  rstl::ncrc_ptr< CRandom16 > mRandom;
  CSimplePool& mStore;
#if !RSTL_PRIME1
  const CCEAnimationSet::EventSetList& mEventSets; // Guessed name.
#endif
#endif
};
CHECK_SIZEOF(CAnimSysContext, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x1c : RSTL_PRIME1 ? 0x10 : 0x18)

#endif // _CANIMSYSCONTEXT
