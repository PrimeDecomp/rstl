#ifndef _CPARTICLESORTEDSYSTEMDATAFACTORY
#define _CPARTICLESORTEDSYSTEMDATAFACTORY

#include "Kyoto/CFactoryMgr.hpp"
#include "rstl/optional_object.hpp"
#include "rstl/types.h"

class CInputStream;

class CSortedParticleSystemDescription;
class CSimplePool;
class CVParamTransfer;

// Guessed name; class/method spellings follow sibling factories, with no original export known.
class CParticleSortedSystemDataFactory {
public:
  // Stripped, inferred from Prime's decal and projectile factories.
  static rstl::optional_object< TToken< CSortedParticleSystemDescription > >
  GetGeneratorDescToken(CInputStream& in, CSimplePool* pool);
  static CSortedParticleSystemDescription* GetGeneratorDesc(CInputStream& in, CSimplePool* pool);

private:
  static CSortedParticleSystemDescription* CreateGeneratorDescription(CInputStream& in,
                                                                      CSimplePool* pool);
  static bool CreateSRSM(CSortedParticleSystemDescription* desc, CInputStream& in,
                         CSimplePool* pool);
};

// Guessed free-factory name, supported by the SRSC registration and parsed descriptor type.
#if RSTL_KYOTO_BUFFER_FACTORIES
CFactoryFnReturn FSortedParticleSystemDataFactory(const SObjectTag& tag,
                                                  const rstl::auto_ptr< uchar >& buffer, int size,
                                                  const CVParamTransfer& transfer);
#else
CFactoryFnReturn FSortedParticleSystemDataFactory(const SObjectTag& tag, CInputStream& in,
                                                  const CVParamTransfer& transfer);
#endif

#endif // _CPARTICLESORTEDSYSTEMDATAFACTORY
