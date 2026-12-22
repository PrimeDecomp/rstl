#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"
#include "Kyoto/Animation/CPASDatabase.hpp"
#include "Kyoto/Animation/CPASAnimParmData.hpp"
#include "Kyoto/CRandom16.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "rstl/algorithm.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CPASDatabase::CPASDatabase(CInputStream& in) : mDefaultState(-1), mStatePresent(64, false) {
  in.Get< int >();

  const uint stateCount = in.Get< uint >();
  mStates.reserve(stateCount);
  const int defaultState = in.Get< int >();
  for (int i = 0; i < stateCount; i++) {
    AddAnimState(CPASAnimState(in));
  }

  if (stateCount != 0 && defaultState >= 0) {
    SetDefaultState(defaultState);
  }
}
#else

CPASDatabase::CPASDatabase(CInputStream& in) : mDefaultState(-1) {
  in.Get< int >();

  const uint stateCount = in.Get< uint >();
  mStates.reserve(stateCount);
  const int defaultState = in.Get< int >();
  for (int i = 0; i < stateCount; i++) {
    AddAnimState(CPASAnimState(in));
  }

  if (stateCount != 0) {
    SetDefaultState(defaultState);
  }
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
SPASAnimSelection CPASDatabase::FindBestAnimation(const CPASAnimParmData& data,
                                                  int ignoreAnim) const {
  rstl::vector< CPASAnimState >::const_iterator it =
      rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(data.GetStateId()));
  if (it != mStates.end()) {
    CRandom16 random(0x1234);
    return it->FindBestAnimation(data.GetAnimParmData(), random, ignoreAnim);
  }
  return SPASAnimSelection(0.f, -1, -1);
}
#else
rstl::pair< float, int > CPASDatabase::FindBestAnimation(const CPASAnimParmData& data,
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
  return rstl::pair< float, int >(0.f, -1);
}
#endif

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
SPASAnimSelection CPASDatabase::FindBestAnimation(const CPASAnimParmData& data, CRandom16& random,
                                                  int ignoreAnim) const {
  rstl::vector< CPASAnimState >::const_iterator it =
      rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(data.GetStateId()));
  if (it != mStates.end()) {
    return it->FindBestAnimation(data.GetAnimParmData(), random, ignoreAnim);
  }
  return SPASAnimSelection(0.f, -1, -1);
}

bool CPASDatabase::HasState(int id) const { return mStatePresent[id]; }
#else
rstl::pair< float, int > CPASDatabase::FindBestAnimation(const CPASAnimParmData& data,
                                                         CRandom16& random, int ignoreAnim) const {
#if RSTL_PRIME1
  AUTO(it, rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(data.GetStateId())));
#else
  rstl::vector< CPASAnimState >::const_iterator it =
      rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(data.GetStateId()));
#endif
  if (it != mStates.end()) {
    return it->FindBestAnimation(data.GetAnimParmData(), random, ignoreAnim);
  }
  return rstl::pair< float, int >(0.f, -1);
}

#if RSTL_PRIME1
size_t CPASDatabase::GetNumAnimStates() const { return mStates.size(); }
#endif

bool CPASDatabase::HasState(int id) const {
  rstl::vector< CPASAnimState >::const_iterator it =
      rstl::binary_find(mStates.begin(), mStates.end(), CPASAnimState(id));
  return it != mStates.end();
}
#endif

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

