#ifndef _CPARTICLESPAWNSYSTEMDATAFACTORY
#define _CPARTICLESPAWNSYSTEMDATAFACTORY

#include "rstl/types.h"
#include "Kyoto/CFactoryMgr.hpp"
#include "rstl/optional_object.hpp"

class CInputStream;

class CSpawnSystemDescription;
class CSimplePool;
class CVParamTransfer;

// Reconstructed class/method names follow the sibling particle factories; no original export is known.
class CParticleSpawnSystemDataFactory {
public:
  // Stripped, inferred from Prime's decal and projectile factories.
  static rstl::optional_object< TToken< CSpawnSystemDescription > >
  GetGeneratorDescToken(CInputStream& in, CSimplePool* pool);
  static CSpawnSystemDescription* GetGeneratorDesc(CInputStream& in, CSimplePool* pool);

private:
  static CSpawnSystemDescription* CreateGeneratorDescription(CInputStream& in, CSimplePool* pool);
  static bool CreateSPSM(CSpawnSystemDescription* desc, CInputStream& in, CSimplePool* pool);
};

// Guessed free-factory name, supported by the SPSC registration and parsed descriptor type.
#if RSTL_KYOTO_BUFFER_FACTORIES
CFactoryFnReturn FSpawnParticleSystemDataFactory(const SObjectTag& tag,
                                                 const rstl::auto_ptr< uchar >& buffer, int size,
                                                 const CVParamTransfer& transfer);
#else
CFactoryFnReturn FSpawnParticleSystemDataFactory(const SObjectTag& tag, CInputStream& in,
                                                 const CVParamTransfer& transfer);
#endif

#endif // _CPARTICLESPAWNSYSTEMDATAFACTORY
