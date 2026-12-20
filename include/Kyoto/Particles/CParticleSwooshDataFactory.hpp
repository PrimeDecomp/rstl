#ifndef _CPARTICLESWOOSHDATAFACTORY
#define _CPARTICLESWOOSHDATAFACTORY
#include "rstl/RstlVersions.h"
#include "Kyoto/CFactoryFnReturn.hpp"
#include "Kyoto/Particles/CSwooshDescription.hpp"
#include "Kyoto/CFactoryMgr.hpp"
#include "rstl/optional_object.hpp"

class CInputStream;

class CSimplePool;
class CSwooshDescription;

class CParticleSwooshDataFactory {
public:
  // Stripped, inferred from Prime's decal and projectile factories.
  static rstl::optional_object< TToken< CSwooshDescription > >
  GetGeneratorDescToken(CInputStream& in, CSimplePool* pool);
  static CSwooshDescription* GetGeneratorDesc(CInputStream& in, CSimplePool* pool);
#if !RSTL_PRIME1
private:
#endif

  static CSwooshDescription* CreateGeneratorDescription(CInputStream& in, CSimplePool* pool);
  static bool CreateWPSM(CSwooshDescription* desc, CInputStream& in, CSimplePool* pool);
};

#if RSTL_KYOTO_BUFFER_FACTORIES
CFactoryFnReturn FParticleSwooshDataFactory(const SObjectTag& tag,
                                            const rstl::auto_ptr< uchar >& buffer, int size,
                                            const CVParamTransfer& transfer);
#else
RSTL_PRIME1_CONST CFactoryFnReturn FParticleSwooshDataFactory(const SObjectTag& tag,
                                                              CInputStream& in,
                                                              const CVParamTransfer& transfer);
#endif

#endif
