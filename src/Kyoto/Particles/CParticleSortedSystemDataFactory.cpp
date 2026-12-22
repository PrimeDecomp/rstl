#include "Kyoto/Particles/CParticleSortedSystemDataFactory.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"

#include "Kyoto/CRandom16.hpp"
#include "Kyoto/CVParamTransfer.hpp"
#include "Kyoto/Particles/CParticleDataFactory.hpp"
#include "Kyoto/Particles/CSortedParticleSystemDescription.hpp"
#include "Kyoto/Particles/CSpawnSystemKeyframeData.hpp"

#if RSTL_KYOTO_BUFFER_FACTORIES
CFactoryFnReturn FSortedParticleSystemDataFactory(const SObjectTag& tag,
                                                  const rstl::auto_ptr< uchar >& buffer, int size,
                                                  const CVParamTransfer& transfer) {
  CMemoryInStream in(buffer.get(), size);
  rstl::rc_ptr< IVParamObj > obj = transfer.GetObj();
  CSimplePool* pool = static_cast< TObjOwnerParam< CSimplePool* >* >(obj.GetPtr())->GetData();
  CSortedParticleSystemDescription* desc =
      CParticleSortedSystemDataFactory::GetGeneratorDesc(in, pool);
  return desc;
}
#else
CFactoryFnReturn FSortedParticleSystemDataFactory(const SObjectTag& tag, CInputStream& in,
                                                  const CVParamTransfer& transfer) {
  rstl::rc_ptr< IVParamObj > obj = transfer.GetObj();
  CSimplePool* pool = static_cast< TObjOwnerParam< CSimplePool* >* >(obj.GetPtr())->GetData();
  CSortedParticleSystemDescription* desc =
      CParticleSortedSystemDataFactory::GetGeneratorDesc(in, pool);
  return desc;
}
#endif

rstl::optional_object< TToken< CSortedParticleSystemDescription > >
CParticleSortedSystemDataFactory::GetGeneratorDescToken(CInputStream& in, CSimplePool* pool) {
  CSortedParticleSystemDescription* desc = GetGeneratorDesc(in, pool);
  if (desc == nullptr) {
    return rstl::optional_object_null();
  }
  return TToken< CSortedParticleSystemDescription >(desc);
}

CSortedParticleSystemDescription*
CParticleSortedSystemDataFactory::GetGeneratorDesc(CInputStream& in, CSimplePool* pool) {
  rstl::vector< uint > resources;
  return CreateGeneratorDescription(in, pool);
}

CSortedParticleSystemDescription*
CParticleSortedSystemDataFactory::CreateGeneratorDescription(CInputStream& in, CSimplePool* pool) {
  const FourCC classId = CParticleDataFactory::GetClassID(in);
  if (classId != 'SRSM') {
    return nullptr;
  }
  CSortedParticleSystemDescription* desc = rs_new_line(82) CSortedParticleSystemDescription();
  CreateSRSM(desc, in, pool);
  return desc;
}

bool CParticleSortedSystemDataFactory::CreateSRSM(CSortedParticleSystemDescription* desc,
                                                  CInputStream& in, CSimplePool* pool) {
  bool done = false;
  CRandom16 random(99);
  while (!done) {
    CGlobalRandom globalRandom(random);
    const FourCC classId = CParticleDataFactory::GetClassID(in);
    switch (classId) {
    case 'SPWN': {
      const FourCC childId = CParticleDataFactory::GetClassID(in);
      if (childId == 'CNST') {
        desc->mSPWN = rs_new_line(107) CSpawnSystemKeyframeData(in);
        desc->mSPWN->LoadAllSpawnedSystemTokens(pool);
      }
      break;
    }
    case '_END':
      done = true;
      break;
    default:
      return false;
    }
  }
  return true;
}

