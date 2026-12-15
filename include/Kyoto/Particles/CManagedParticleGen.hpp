#ifndef _CMANAGEDPARTICLEGEN
#define _CMANAGEDPARTICLEGEN
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#include "Kyoto/CDependencyGroupToken.hpp"
#include "Kyoto/Particles/CParticleGen.hpp"
#include "Kyoto/SObjectTag.hpp"
#include "rstl/optional_object.hpp"
#include "rstl/single_ptr.hpp"

class CElementGen;
class CParticleElectric;
class CParticleSortedSystem;
class CParticleSpawnSystem;
class CParticleSwoosh;

// Class name, mAssetTag and the typed generator accessors come from Corruption diagnostics; the
// Echoes correspondence is reconstructed. Owns an effect token, optional dependencies and a
// lazily created generator. Other method and member names are guessed.
class CManagedParticleGen {
public:
  CManagedParticleGen(const CToken& effect, const CDependencyGroupToken& group);
  ~CManagedParticleGen();

  bool Update(double dt);
  void Render() const;
  void SetOrientation(const CTransform4f& orientation);
  void SetTranslation(const CVector3f& translation);
  void SetParticleEmission(bool emitting);
  void SetGeneratorRate(float rate);
  void Load(bool createGenerator);
  void Unload();

private:
  void CreateGenerator();

  const CElementGen* GetElementGen() const;
  CElementGen* ElementGen();
  const CParticleSwoosh* GetSwoosh() const;
  CParticleSwoosh* Swoosh();
  const CParticleElectric* GetElectric() const;
  CParticleElectric* Electric();
  const CParticleSortedSystem* GetSortedSystem() const;
  CParticleSortedSystem* SortedSystem();
  const CParticleSpawnSystem* GetSpawnSystem() const;
  CParticleSpawnSystem* SpawnSystem();

  CToken mEffect;
  SObjectTag mAssetTag;
  rstl::optional_object< CDependencyGroupToken > mDependencies;
  rstl::single_ptr< CParticleGen > mGenerator;
  float mMaxIdleTime;
  float mIdleTime;
  bool mKeepAlive : 1;
  bool mCreatePending : 1;
  bool mUseSystemDeletable : 1;
};
CHECK_SIZEOF(CManagedParticleGen, RSTL_CORRUPTION ? 0x50 : 0x44)

#endif // _CMANAGEDPARTICLEGEN
