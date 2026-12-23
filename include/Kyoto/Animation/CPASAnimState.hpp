#ifndef _CPASANIMSTATE
#define _CPASANIMSTATE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/CRandom16.hpp"

#include "rstl/types.h"

#include "Kyoto/Animation/CPASAnimInfo.hpp"
#include "Kyoto/Animation/CPASAnimParm.hpp"
#include "Kyoto/Animation/CPASParmInfo.hpp"
#include "Kyoto/Animation/CharacterCommon.hpp"

#include "rstl/pair.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/vector.hpp"
class CRandom16;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
struct SPASAnimSelection { // Guessed name.
  SPASAnimSelection(float weight, int animId, int animIndex = -1)
  : mWeight(weight), mAnimId(animId), mAnimIndex(animIndex) {}
  bool IsValid() const { return mAnimId >= 0; }
  float mWeight;
  int mAnimId;
  int mAnimIndex;
};
CHECK_SIZEOF(SPASAnimSelection, 0xC)
// Guessed name; what the search keeps for each of the best animations.
typedef SPASAnimSelection TCachedSelection;
#else
typedef rstl::pair< float, int > SPASAnimSelection;
typedef int TCachedSelection;
#endif

class CPASAnimState {
public:
  CPASAnimState(int id);
  CPASAnimState(CInputStream& in);

  CPASAnimParm GetAnimParmData(int, unsigned int) const;
  // Guessed name; reconstructed from Prime's stripped editing method.
  void AddAnimParmData(int animId, const rstl::reserved_vector< CPASAnimParm, 8 >& parms);
  const CPASAnimInfo* GetAnimInfoByIndex(int index) const; // Guessed name.

  SPASAnimSelection FindBestAnimation(const rstl::reserved_vector< CPASAnimParm, 8 >& parms,
                                      CRandom16& random, int ignoreAnim) const;

  pas::EAnimationState GetStateId() const { return mId; }
  bool HasAnims() const { return static_cast< uint >(mAnims.size()) != 0; }
  int GetNumAnims() const { return mAnims.size(); }

  bool operator<(const CPASAnimState& rhs) const { return mId < rhs.mId; }

private:
  float ComputeExactMatchWeight(uint idx, const CPASAnimParm& parm,
                                CPASAnimParm::UParmValue value) const;
  float ComputePercentErrorWeight(uint idx, const CPASAnimParm& parm,
                                  CPASAnimParm::UParmValue value) const;
  float ComputeAngularPercentErrorWeight(uint idx, const CPASAnimParm& parm,
                                         CPASAnimParm::UParmValue value) const;
  TCachedSelection PickRandomAnimation(CRandom16& random) const;

  pas::EAnimationState mId;
  rstl::vector< CPASParmInfo > mParms;
  rstl::vector< CPASAnimInfo > mAnims;
  mutable rstl::vector< TCachedSelection > mSelectionCache;
};
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1 || RSTL_VERSION < RSTL_R3IJ
CHECK_SIZEOF(CPASAnimState, 0x34)
#endif

#endif // _CPASANIMSTATE
