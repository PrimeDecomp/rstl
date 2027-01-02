#ifndef _CPARTICLEGEN
#define _CPARTICLEGEN
#include "rstl/RstlVersions.h"

#include "Kyoto/SObjectTag.hpp"
#include "Kyoto/Graphics/CColor.hpp"
#include "Kyoto/Graphics/CLight.hpp"
#include "Kyoto/Math/CAABox.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "Kyoto/Particles/CWarp.hpp"

#include "rstl/list.hpp"
#include "rstl/optional_object.hpp"
#include "rstl/pair.hpp"

class CAABox;
class CColor;
class CLight;
class CTransform4f;
class CVector3f;

class CWarp;

class CParticleGen {
public:
#if !RSTL_PRIME1
  CParticleGen()
  : mDrawFlags(0)
#if RSTL_KYOTO_PARTICLE_GEN_EXTRA_FIELD
  , x1c_(2)
#endif
  {}
#endif

  virtual ~CParticleGen() = 0;
  virtual const bool Update(double) = 0;
  virtual void Render() = 0;
  virtual void SetOrientation(const CTransform4f& orientation) = 0;
  virtual void SetTranslation(const CVector3f& translation) = 0;
  virtual void SetGlobalOrientation(const CTransform4f& orientation) = 0;
  virtual void SetGlobalTranslation(const CVector3f& translation) = 0;
  virtual void SetGlobalScale(const CVector3f& scale) = 0;
  virtual void SetLocalScale(const CVector3f& scale) = 0;
  virtual void SetParticleEmission(bool emission) = 0;
  virtual void SetModulationColor(const CColor& col) = 0;
#if !RSTL_PRIME1_DEMO
  virtual void SetGeneratorRate(const float rate) {}
#endif
#if !RSTL_PRIME1
  // Names of the draw-flag methods are hypotheses based on the sDrawFlags/sDrawMask Wii exports.
  virtual void SetDrawFlags(uint flags) { mDrawFlags = flags; }
#endif

  virtual const CTransform4f& GetOrientation() const = 0;
  virtual const CVector3f& GetTranslation() const = 0;
  virtual const CTransform4f& GetGlobalOrientation() const = 0;
  virtual const CVector3f& GetGlobalTranslation() const = 0;
  virtual const CVector3f& GetGlobalScale() const = 0;
  virtual bool GetParticleEmission() const = 0;
  virtual const CColor& GetModulationColor() const = 0;
#if !RSTL_PRIME1_DEMO
  virtual float GetGeneratorRate() const { return 1.f; }
#endif
#if !RSTL_PRIME1
  virtual int GetEmitterTime() const = 0;
  virtual uint GetDrawFlags() const { return mDrawFlags; }
  virtual bool ShouldDraw() const;
  virtual int GetSystemCount() const = 0;
#else
  bool ShouldDraw() const { return true; }
#endif

  virtual bool IsSystemDeletable() const = 0;
  virtual rstl::optional_object< CAABox > GetBounds() const = 0;
  virtual int GetParticleCount() const = 0;
  virtual bool SystemHasLight() const = 0;
  virtual CLight GetLight() const = 0;
  virtual void DestroyParticles() = 0;
  virtual void AddModifier(CWarp*);
#if RSTL_PRIME1_DEMO
  // Added after the Prime demo; its own form of the callers is not known yet.
  void SetGeneratorRate(const float rate);
  float GetGeneratorRate() const;
  uint Get4CharId() const;
#else
  virtual uint Get4CharId() const = 0;
#endif

#if !RSTL_PRIME1
  static uint sDrawFlags;
  static uint sDrawMask;
#endif

protected:
  rstl::list< CWarp* > mModifiersList;
#if !RSTL_PRIME1
private:
  uint mDrawFlags;
#if RSTL_KYOTO_PARTICLE_GEN_EXTRA_FIELD
  uint x1c_;
#endif
#endif

};

inline CParticleGen::~CParticleGen() {}

#if !RSTL_PRIME1
inline bool CParticleGen::ShouldDraw() const {
  const uint mask = sDrawMask;
  const uint flags = sDrawFlags;
  const uint drawFlags = GetDrawFlags();
  return (drawFlags & mask) == flags;
}
#endif

#endif // _CPARTICLEGEN
