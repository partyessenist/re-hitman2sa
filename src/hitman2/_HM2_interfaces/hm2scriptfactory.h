#ifndef REH2_HM2SCRIPTFACTORY_H
#define REH2_HM2SCRIPTFACTORY_H

#include "engine/zstdlib/dllbase.h"
#include "hm2_event_translators.h"

class OpaqueFactory_t;

#pragma pack(push, 1)
class ZHm2ScriptInterfaceDll : public ZDllBase
{
public:
    ZHm2ScriptInterfaceDll();
    virtual ~ZHm2ScriptInterfaceDll();
    virtual void Init();
    virtual void End();

private:
    OpaqueFactory_t* factory;
    bool initialized;
    Signature_s_EventTranslator_t* signature_s;
    Signature_i_EventTranslator_t* signature_i;
    Signature_ii_EventTranslator_t* signature_ii;
    Signature_iii_EventTranslator_t* signature_iii;
    Signature_is_EventTranslator_t* signature_is;
    Signature_isi_EventTranslator_t* signature_isi;
    Signature_if_EventTranslator_t* signature_if;
    Signature_f_EventTranslator_t* signature_f;
    Signature_fff_EventTranslator_t* signature_fff;
    Signature_ptri_EventTranslator_t* signature_ptri;
    HM2_Heavy_EventTranslator_t* heavy;
    HM2SoundEventTranslator_t* sound;
    HM2EmptyEventTranslator_t* empty;
    HM2ProjectilHit_Translator_t* projectileHit;
    VehicleEventTranslator_t vehicle;
};
#pragma pack(pop)

#endif
