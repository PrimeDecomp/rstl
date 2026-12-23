#ifndef _CPARTICLEELECTRICDATAFACTORY
#define _CPARTICLEELECTRICDATAFACTORY
#include "rstl/RstlVersions.h"
#include "rstl/optional_object.hpp"

#include "Kyoto/CFactoryFnReturn.hpp"
#include "Kyoto/CFactoryMgr.hpp"

class CInputStream;

class CElectricDescription;
class CSimplePool;

class CParticleElectricDataFactory {
public:
  // Guessed name
  static rstl::optional_object< TToken< CElectricDescription > >
  GetGeneratorDescToken(CInputStream& in, CSimplePool* pool);
  static CElectricDescription* GetGeneratorDesc(CInputStream& in, CSimplePool* pool);

private:
  static CElectricDescription* CreateGeneratorDescription(CInputStream& in, CSimplePool* pool);
  static void LoadELSMTokens(CElectricDescription* desc);
  static bool CreateELSM(CElectricDescription* desc, CInputStream& in, CSimplePool* pool);
};

#if RSTL_KYOTO_BUFFER_FACTORIES
CFactoryFnReturn FParticleElectricDataFactory(const SObjectTag& tag,
                                              const rstl::auto_ptr< uchar >& buffer, int size,
                                              const CVParamTransfer& transfer);
#else
RSTL_PRIME1_CONST CFactoryFnReturn FParticleElectricDataFactory(const SObjectTag& tag,
                                                                CInputStream& in,
                                                                const CVParamTransfer& transfer);
#endif

#endif // _CPARTICLEELECTRICDATAFACTORY
