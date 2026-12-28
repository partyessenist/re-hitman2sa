#define REH2_INLINE_TIME_CONVERSION
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/zmath_inline.h"

// The earlier CheckBorderCrossX export names CBorderCross. Private method names are provisional.
#pragma pack(push, 1)
class CBorderCross : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void TimeUpdate();
    virtual void End();
    void CheckBorder();
    void SendMessage(unsigned short);

    float m_border;
    float m_position[3];
    float m_previous[3];
    float m_matrix[9];
    unsigned int m_target;
    unsigned short m_left;
    unsigned short m_right;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CheckBorderCrossX_ClassInfo(
    "ZGEOM_CheckBorderCrossX", sizeof(CBorderCross), 0, "CheckBorderCrossX", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::TimeUpdate | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CBorderCross>::AllocOne);

void CBorderCross::Init(ZGEOM*, DBREAD& input)
{
    SetTimerInterval(0.5f);
    m_border = static_cast<float>(input);
    m_target = static_cast<unsigned int>(input);
    m_left = static_cast<unsigned short>(input);
    m_right = static_cast<unsigned short>(input);
    m_geom->GetRootTM(m_matrix, m_position);
    vcpy(m_previous, m_position);
}

void CBorderCross::End()
{
}

void CBorderCross::TimeUpdate()
{
    CheckBorder();
}

void CBorderCross::CheckBorder()
{
    m_geom->GetRootTM(m_matrix, m_position);
    if (m_previous[0] > m_border && m_position[0] < m_border)
        SendMessage(m_left);
    else if (m_previous[0] < m_border && m_position[0] > m_border)
        SendMessage(m_right);
    vcpy(m_previous, m_position);
}

void CBorderCross::SendMessage(unsigned short message)
{
    unsigned int self = ConvPtr(m_geom);
    if (!m_target)
        m_target = self;
    m_geom->SendCommand(m_target, message, (void*)self);
}
