#ifndef _CPASDATABASE
#define _CPASDATABASE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/CRandom16.hpp"

#include "rstl/types.h"

#include "Kyoto/Animation/CPASAnimState.hpp"

#include "rstl/bit_vector.hpp"
#include "rstl/pair.hpp"
#include "rstl/vector.hpp"

class CPASAnimParmData;
class CRandom16;

class CPASDatabase {

public:
  CPASDatabase(CInputStream& in);

  bool HasState(int id) const;
  const CPASAnimState* GetAnimState(int) const;

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  SPASAnimSelection FindBestAnimation(const CPASAnimParmData& data, int ignoreAnim) const;
  SPASAnimSelection FindBestAnimation(const CPASAnimParmData&, CRandom16&, int) const;
#else
  rstl::pair< float, int > FindBestAnimation(const CPASAnimParmData& data, int ignoreAnim) const;
  rstl::pair< float, int > FindBestAnimation(const CPASAnimParmData&, CRandom16&, int) const;
#endif

  size_t GetNumAnimStates() const;
  const CPASAnimState* GetAnimStateByIndex(int index) const;

  void AddAnimState(const CPASAnimState& state);
  int GetDefaultState() const { return mDefaultState; }
  void SetDefaultState(int state);

private:
  rstl::vector< CPASAnimState > mStates;
  int mDefaultState;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  rstl::bit_vector<> mStatePresent; // Guessed name.
#endif
};
CHECK_SIZEOF(CPASDatabase, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x28 : 0x14)

#endif // _CPASDATABASE
