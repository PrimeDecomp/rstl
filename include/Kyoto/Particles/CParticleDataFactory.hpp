#ifndef _CPARTICLEDATAFACTORY
#define _CPARTICLEDATAFACTORY
#include "rstl/RstlVersions.h"

#include "Kyoto/CSimplePool.hpp"
#include "Kyoto/Particles/CElectricDescription.hpp"
#include "Kyoto/Particles/CGenDescription.hpp"

#include "Kyoto/Particles/IElement.hpp"
#include "Kyoto/TToken.hpp"

#include "Kyoto/SObjectTag.hpp"
#include "rstl/optional_object.hpp"
#include "rstl/vector.hpp"

// Guessed name. The asset ID that stands for no asset in particle data.
#if RSTL_KYOTO_ASSET_ID_CLASS
#define kNoParticleAssetId kInvalidAssetId
#else
#define kNoParticleAssetId 0
#endif

class CInputStream;

class CElectricDescription;
class CGenDescription;
class CModel;
class CSimplePool;
class CSwooshDescription;

class CParticleDataFactory {
public:
  static CGenDescription* GetGeneratorDesc(CInputStream& in, CSimplePool* pool, CAssetId id);
  static CGenDescription* CreateGeneratorDescription(CInputStream&,
                                                     rstl::vector< CAssetId >& assets, CAssetId id,
                                                     CSimplePool* pool);
  static void LoadGPSMTokens(CGenDescription* desc);
  static bool CreateGPSM(CGenDescription* desc, CInputStream& in,
                         rstl::vector< CAssetId >& resources, CSimplePool* pool);
  static CUVElement* GetTextureElement(CInputStream& in, CSimplePool* resPool);
  static CColorElement* GetColorElement(CInputStream& in);
  static CModVectorElement* GetModVectorElement(CInputStream& in);
  static CEmitterElement* GetEmitterElement(CInputStream& in);
  static CVectorElement* GetVectorElement(CInputStream& in);
  static CRealElement* GetRealElement(CInputStream& in);
  static CIntElement* GetIntElement(CInputStream& in);

  static float GetReal(CInputStream& in);
  static int GetInt(CInputStream& in);
  static bool GetBool(CInputStream& in);
  static int GetBitflag(CInputStream& in);

  static FourCC GetClassID(CInputStream& in);
  static rstl::optional_object< TToken< CModel > > GetModel(CInputStream& in, CSimplePool* pool);
  static rstl::optional_object< TToken< CGenDescription > >
  GetChildGeneratorDesc(CInputStream& in, CSimplePool* pool,
                        const rstl::vector< CAssetId >& resources);
  static rstl::optional_object< TToken< CGenDescription > >
  GetChildGeneratorDesc(CAssetId id, CSimplePool* pool, const rstl::vector< CAssetId >& resources);
  static rstl::optional_object< TToken< CSwooshDescription > >
  GetSwooshGeneratorDesc(CInputStream& in, CSimplePool* pool);
  static rstl::optional_object< TToken< CElectricDescription > >
  GetElectricGeneratorDesc(CInputStream& in, CSimplePool* pool);
};

#endif // _CPARTICLEDATAFACTORY
