#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"
#include "Kyoto/Animation/CPASDatabase.hpp"
#include "Kyoto/Animation/CPASAnimParmData.hpp"
#include "Kyoto/CRandom16.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "rstl/algorithm.hpp"

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#define NO_ANIM_SELECTION SPASAnimSelection(0.f, -1, -1)
#else
#define NO_ANIM_SELECTION SPASAnimSelection(0.f, -1)
#endif

CPASDatabase::CPASDatabase(CInputStream& in)
: mDefaultState(-1)
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
, mStatePresent(64, false)
#endif
{
  in.Get< int >();

  const uint stateCount = in.Get< uint >();
  mStates.reserve(stateCount);
  const int defaultState = in.Get< int >();
  for (int i = 0; i < stateCount; i++) {
    AddAnimState(CPASAnimState(in));
  }

  if (stateCount != 0
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      && defaultState >= 0
#endif
  ) {
    SetDefaultState(defaultState);
  }
}

SPASAnimSelection CPASDatabase::FindBestAnimation(const CPASAnimParmData& data,
                                                  int ignoreAnim) const {
#if RSTL_PRIME1
  AUTO(it, rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(data.GetStateId())));
#else
  rstl::vector< CPASAnimState >::const_iterator it =
      rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(data.GetStateId()));
#endif
  if (it != mStates.end()) {
    CRandom16 random(0x1234);
    return it->FindBestAnimation(data.GetAnimParmData(), random, ignoreAnim);
  }
  return NO_ANIM_SELECTION;
}

SPASAnimSelection CPASDatabase::FindBestAnimation(const CPASAnimParmData& data, CRandom16& random,
                                                  int ignoreAnim) const {
#if RSTL_PRIME1
  AUTO(it, rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(data.GetStateId())));
#else
  rstl::vector< CPASAnimState >::const_iterator it =
      rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(data.GetStateId()));
#endif
  if (it != mStates.end()) {
    return it->FindBestAnimation(data.GetAnimParmData(), random, ignoreAnim);
  }
  return NO_ANIM_SELECTION;
}

#if RSTL_PRIME1
size_t CPASDatabase::GetNumAnimStates() const { return mStates.size(); }
#endif

bool CPASDatabase::HasState(int id) const {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  return mStatePresent[id];
#else
  rstl::vector< CPASAnimState >::const_iterator it =
      rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(id));
  return it != mStates.end();
#endif
}

const CPASAnimState* CPASDatabase::GetAnimState(int id) const {
  return rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(id)).get_pointer();
}

#if RSTL_PRIME1
const CPASAnimState* CPASDatabase::GetAnimStateByIndex(int index) const {
  return &mStates[index];
}
#endif

void CPASDatabase::SetDefaultState(int state) { mDefaultState = state; }

void CPASDatabase::AddAnimState(const CPASAnimState& state) {
  const rstl::vector< CPASAnimState >::iterator it =
      rstl::lower_bound(mStates.begin(), mStates.end(), state);
  mStates.insert(it, state);
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  mStatePresent[state.GetStateId()] = true;
#endif
}

