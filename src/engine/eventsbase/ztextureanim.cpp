#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zstdlib/zmath.h"

// Windows registration identifies the event. The class and source names are provisional.
#pragma pack(push, 1)
class ZTextureAnim : public CBaseEvent<ZSTDOBJ>
{
public:
    ZTextureAnim();
    virtual void Init(ZSTDOBJ*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    void ReadInput(DBREAD&);

    float m_fps;
    float m_frame;
};
#pragma pack(pop)

// Provisional editor descriptor name, following pszVertAnimParameters.
static const char* pszTextureAnimParameters = "float FPS=25;";

__declspec(dllexport) ZROUTCLASSINFO ZSTDOBJ_TextureAnim_ClassInfo(
    "ZSTDOBJ_TextureAnim", sizeof(ZTextureAnim), 0, "TextureAnim", "ZSTDOBJ",
    100, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZTextureAnim>::AllocOne);

ZTextureAnim::ZTextureAnim()
{
    m_frame = 0.0f;
}

void ZTextureAnim::ReadInput(DBREAD& input)
{
    m_fps = input;
}

void ZTextureAnim::Init(ZSTDOBJ*, DBREAD& input)
{
    ReadInput(input);
    m_geom->CameraMessages(true);
}

bool ZTextureAnim::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_frame;
    return true;
}

bool ZTextureAnim::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_frame;
    ReadInput(*GetInput());
    return true;
}

int ZTextureAnim::Command(unsigned short command, void*)
{
    if (command == CameraCommand::Enter)
        g_pSysInterface->m_renderer->m_frame->SetPrimTextureFrameNr(m_geom->m_pBaseGeom, m_frame);
    return 0;
}

void ZTextureAnim::FrameUpdate()
{
    unsigned int count;
    unsigned int prim = m_geom->m_pBaseGeom->Prim();
    if (!g_pSysInterface->m_renderer->m_frame->GetPrimTextureAnimData(
            prim, &count))
    {
        Remove();
        return;
    }
    m_frame += g_pSysInterface->m_frameDelta * m_fps;
    m_frame = FloatRemainder(m_frame, (float)count);
    g_pSysInterface->m_renderer->m_frame->SetPrimTextureFrameNr(m_geom->m_pBaseGeom, m_frame);
}
