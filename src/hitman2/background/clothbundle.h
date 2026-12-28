#ifndef REH2_CLOTHBUNDLE_H
#define REH2_CLOTHBUNDLE_H

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/reftab.h"
#include "engine/ref.h"
#include "engine/zstdlib/ccom.h"

#pragma pack(push, 1)
class CClothBundle : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    void LoadInit(DBREAD&);
    virtual int Command(unsigned short, void*);
    void MakeVisible();

    static void ActivateBundle(ZGEOM* const& bundle)
    {
        bundle->MakeActive();
        bundle->m_pBaseGeom->MakeDynamic(true);
        bundle->m_pBaseGeom->SetAutoRoomAssign(true);
        bundle->Hide(false);
        bundle->m_pBaseGeom->SetControl(0, GeomCollision::Hero);
    }

    void AddAction();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void InitData(REF);
    virtual REF GetHitmanAs() const { return m_hitmanAs; }

    unsigned short m_changeClothes;
    REF m_hitmanAs;
    unsigned int m_unknown_0078;
    char* m_action;
    bool m_managed;
};

class CClothBundleControl : public CBaseEvent<ZGROUP>
{
public:
    // Only the two accessed words of each REFTAB entry are known.
    struct SClothBundleInfo
    {
        REF hitmanAs;
        REFTAB* bundles;
    };

    static CClothBundleControl* Current()
    {
        REF ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "ClothBundleControl");
        return static_cast<CClothBundleControl*>(ResolveReference(ref));
    }

    CClothBundleControl();
    virtual ~CClothBundleControl();
    virtual void Init(ZGROUP*, DBREAD&);
    SClothBundleInfo* AddInfo();
    void AddClothBundleToList(REF, REF);
    void InitClothBundles(REFTAB*);
    SClothBundleInfo* GetClothBundleInfo(REF);
    ZGEOM* CreateBundle(float*, float*, REF);
    ZGEOM* FindBestClothBundle(float*, SClothBundleInfo*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    REFTAB* m_list;
};
#pragma pack(pop)

#endif
