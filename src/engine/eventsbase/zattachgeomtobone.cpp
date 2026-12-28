#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\zattachgeomtobone.cpp"

#include "zattachgeomtobone.h"
#include "engine/geomsextend/zlnkobj.h"

static const char* pszAttachGeomToBoneParams =
    "ZGEOMREF rGeomToAttach;"
    "enum BoneId={NONE,GROUND,PELVIS,LEFT_THIGH,LEFT_CALF,LEFT_FOOT,LEFT_TOE,RIGHT_THIGH,"
    "RIGHT_CALF,RIGHT_FOOT,RIGHT_TOE,SPINE,SPINE_1,SPINE_2,LEFT_CLAVICLE,LEFT_UPPER_ARM,"
    "LEFT_FOREARM,LEFT_HAND,RIGHT_CLAVICLE,RIGHT_UPPER_ARM,RIGHT_FOREARM,RIGHT_HAND,NECK,HEAD,"
    "TAIL_1,TAIL_2,TAIL_3,PONYTAIL,RIGHT_FINGER_0,RIGHT_FINGER_0_1,RIGHT_FINGER_0_2,"
    "RIGHT_FINGER_1,RIGHT_FINGER_1_1,RIGHT_FINGER_1_2,RIGHT_FINGER_2,RIGHT_FINGER_2_1,"
    "RIGHT_FINGER_2_2,RIGHT_FINGER_3,RIGHT_FINGER_3_1,RIGHT_FINGER_3_2,RIGHT_FINGER_4,"
    "RIGHT_FINGER_4_1,RIGHT_FINGER_4_2,LEFT_FINGER_0,LEFT_FINGER_0_1,LEFT_FINGER_0_2,"
    "LEFT_FINGER_1,LEFT_FINGER_1_1,LEFT_FINGER_1_2,LEFT_FINGER_2,LEFT_FINGER_2_1,"
    "LEFT_FINGER_2_2,LEFT_FINGER_3,LEFT_FINGER_3_1,LEFT_FINGER_3_2,LEFT_FINGER_4,"
    "LEFT_FINGER_4_1,LEFT_FINGER_4_2,JAW,RIGHT_LOWER_LIP,LOWER_LIP,LEFT_LOWER_LIP,"
    "RIGHT_MOUTH_CORNER,LEFT_MOUTH_CORNER,UPPER_LIP,RIGHT_EYEBROW,RIGHT_EYELID,RIGHT_EYE,"
    "FOREHEAD,LEFT_EYE,LEFT_EYELID,LEFT_EYEBROW,RIGHT_CHEEK,LEFT_CHEEK,BIP01};"
    "int UseOwnerDraw=0;";

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_AttachGeomToBone_ClassInfo(
    "ZGEOM_AttachGeomToBone", sizeof(ZAttachGeomToBone), 0, "AttachGeomToBone", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZAttachGeomToBone>::AllocOne);

void ZAttachGeomToBone::Init(ZGEOM* geom, DBREAD& input)
{
    m_object = input;
    if (!g_pSysInterface->m_engine->GeomRefToPtr(m_object))
    {
        (char*)m_geom->CalcTotalName(true);
        Remove();
        return;
    }
    m_bone = input;
    m_ownerDraw = input;
    m_attached = false;
    if (geom)
    {
        if (geom->IsDerivedFrom(ZLNKOBJ::TypeID))
        {
            m_link = static_cast<ZLNKOBJ*>(geom);
            Activate(EventType::FrameUpdate);
            m_attach = REH2_REGISTER_MESSAGE("AttachToBone", 36);
            m_detach = REH2_REGISTER_MESSAGE("DetachFromBone", 37);
        }
        else
        {
            (char*)m_geom->CalcTotalName(true);
            Remove();
        }
    }
}

inline void ZAttachGeomToBone::AttachObject()
{
    m_attached = true;
    ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(m_object);
    if (m_ownerDraw == 1)
        object->m_pBaseGeom->SetOwnerDraw(true);
    m_link->AttachBaseGeomToBone(object->m_pBaseGeom, m_bone, 0, 0);
}

void ZAttachGeomToBone::FrameUpdate()
{
    if (!m_attached)
    {
        AttachObject();
        Deactivate(EventType::FrameUpdate, false);
    }
}

void ZAttachGeomToBone::Attach()
{
    if (!m_attached && m_link)
        AttachObject();
}

void ZAttachGeomToBone::Detach()
{
    if (m_attached && m_link)
    {
        m_attached = false;
        ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(m_object);
        m_link->DetachBaseGeomFromBone(object->m_pBaseGeom, m_bone);
    }
}

int ZAttachGeomToBone::Command(unsigned short command, void*)
{
    if (command == m_attach)
        Attach();
    if (command == m_detach)
        Detach();
    return 0;
}

bool ZAttachGeomToBone::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_link);
    *game << m_attached;
    *game << m_object;
    *game << m_bone;
    *game << m_ownerDraw;
    *game << m_attach;
    *game << m_detach;
    return true;
}

bool ZAttachGeomToBone::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    unsigned int ref;
    *game >> ref;
    m_link = static_cast<ZLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *game >> m_attached;
    *game >> m_object;
    *game >> m_bone;
    *game >> m_ownerDraw;
    *game >> m_attach;
    *game >> m_detach;
    return true;
}
