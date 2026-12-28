#include "engine/system/sysinput.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/renderbase.h"
#include <string.h>

ZSysInput::ZSysInput()
{
    m_devices = new REFTAB(2, 0);
    m_keyboards = 0;
    m_mice = 0;
    m_controllers = 0;
    m_other = 0;
    m_gamepadFlags = 0;
    m_controller = 0;
    m_controlsEnabled = false;
    m_position[0] = m_position[1] = 0.0f;
    m_missingControllerDialogOpen = false;
    g_pSysInput = this;
}

ZSysInput::~ZSysInput()
{
    delete m_devices;
    delete m_keyboards;
    delete m_mice;
    delete m_controllers;
    g_pSysInput = 0;
}

void ZSysInput::TermDevices()
{
    if (m_devices)
    {
        RefRun it;
        m_devices->RunInitNxtRef(&it);
        ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        while (it._RunPtr)
        {
            device->Term();
            delete device;
            m_devices->RunDelRef(&it);
            device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        }
    }
    if (m_keyboards)
    {
        delete m_keyboards;
        m_keyboards = 0;
    }
    if (m_mice)
    {
        delete m_mice;
        m_mice = 0;
    }
    if (m_controllers)
    {
        delete m_controllers;
        m_controllers = 0;
    }
}

void ZSysInput::AcquireDevices()
{
    if (m_devices)
    {
        RefRun it;
        m_devices->RunInitNxtRef(&it);
        ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        while (it._RunPtr)
        {
            device->Acquire();
            device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        }
    }
}

void ZSysInput::UnacquireDevices()
{
    if (m_devices)
    {
        RefRun it;
        m_devices->RunInitNxtRef(&it);
        ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        while (it._RunPtr)
        {
            device->Unacquire();
            device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        }
    }
}

void ZSysInput::SortDevices()
{
    if (m_devices)
    {
        RefRun it;
        m_devices->RunInitNxtRef(&it);
        ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        while (it._RunPtr)
        {
            if (device->IsDeviceType(ZSysInputDeviceBase::KEYBOARD))
            {
                if (!m_keyboards)
                    m_keyboards = new REFTAB(2, 0);
                m_keyboards->Add((unsigned int)device);
            }
            else if (device->IsDeviceType(ZSysInputDeviceBase::MOUSE))
            {
                if (!m_mice)
                    m_mice = new REFTAB(2, 0);
                m_mice->Add((unsigned int)device);
            }
            else if (device->IsDeviceType(ZSysInputDeviceBase::GAMECONTROL))
            {
                if (!m_controllers)
                    m_controllers = new REFTAB(2, 0);
                m_controllers->Add((unsigned int)device);
            }
            device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        }
    }
}

void ZSysInput::ActivateDevices()
{
}

void ZSysInput::DeactivateDevices()
{
}

void ZSysInput::Update()
{
    if (!m_mice)
        return;
    if (!g_pSysInterface->m_useDirectInputMouse)
    {
        static float vOldMousePos[3] = { 0.0f, 0.0f, 0.0f };
        g_pSysInterface->m_mouseDelta[0] = g_pSysInterface->m_mousePosition[0] - vOldMousePos[0];
        g_pSysInterface->m_mouseDelta[1] = g_pSysInterface->m_mousePosition[1] - vOldMousePos[1];
        vOldMousePos[0] = g_pSysInterface->m_mousePosition[0];
        vOldMousePos[1] = g_pSysInterface->m_mousePosition[1];
        vOldMousePos[2] = g_pSysInterface->m_mousePosition[2];
    }
    SMouse* mouse = GetMouseInput(0);
    if (!mouse)
        return;
    float x = m_position[0];
    m_position[0] = x + mouse->m_iMouseX;
    m_position[1] += mouse->m_iMouseY;
    if (m_position[0] < 0.0f)
        m_position[0] = 0.0f;
    if (m_position[0] > g_pSysInterface->m_currentRender->GetSizeX())
        m_position[0] = (float)g_pSysInterface->m_currentRender->GetSizeX();
    if (m_position[1] < 0.0f)
        m_position[1] = 0.0f;
    if (m_position[1] > g_pSysInterface->m_currentRender->GetSizeY())
        m_position[1] = (float)g_pSysInterface->m_currentRender->GetSizeY();
}

ZSysInputDeviceBase* ZSysInput::GetDevice(unsigned int type, unsigned int index)
{
    if (type == ZSysInputDeviceBase::KEYBOARD)
    {
        if (m_keyboards && index <= m_keyboards->Count() - 1)
            return (ZSysInputDeviceBase*)m_keyboards->GetRefNr(index);
    }
    else if (type == ZSysInputDeviceBase::MOUSE)
    {
        if (m_mice && index <= m_mice->Count() - 1)
            return (ZSysInputDeviceBase*)m_mice->GetRefNr(index);
    }
    else if (type == ZSysInputDeviceBase::GAMECONTROL)
    {
        if (m_controllers && index <= m_controllers->Count() - 1)
            return (ZSysInputDeviceBase*)m_controllers->GetRefNr(index);
    }
    else if (type == ZSysInputDeviceBase::FORCEFEEDBACK)
    {
        if (m_other && index <= m_other->Count() - 1)
            return (ZSysInputDeviceBase*)m_other->GetRefNr(index);
    }
    return 0;
}

SMouse* ZSysInput::GetMouseInput(unsigned int index)
{
    // This accessor alone accepts the inclusive Count() boundary.
    if (index > m_mice->Count())
        return 0;
    ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_mice->GetRefNr(index);
    return static_cast<SMouse*>(device->GetDataPtr());
}

SGameController* ZSysInput::GetGameControllerInput(unsigned int index)
{
    if (!m_controllers)
        return 0;
    if (index > m_controllers->Count() - 1)
        return 0;
    ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_controllers->GetRefNr(index);
    return static_cast<SGameController*>(device->GetDataPtr());
}

static inline void MousePosition(float* output, const float* position)
{
    float width = (float)g_pSysInterface->m_currentRender->GetSizeX();
    float height = (float)g_pSysInterface->m_currentRender->GetSizeY();
    float x = (position[0] - width * 0.5f) / width;
    float y = (position[1] - height * 0.5f) / height;
    if (x > 0.5f)
        x = 0.5f;
    if (y > 0.5f)
        y = 0.5f;
    if (x < -0.5f)
        x = -0.5f;
    if (y < -0.5f)
        y = -0.5f;
    output[0] = x;
    output[1] = y;
}

void ZSysInput::GetPosition(float* output)
{
    SMouse* mouse = GetMouseInput(0);
    if (mouse)
    {
        MousePosition(output, m_position);
        output[2] = mouse->m_iMouseWheel;
    }
}

void ZSysInput::GetPositionV2(float* output)
{
    if (GetMouseInput(0))
        MousePosition(output, m_position);
}

int ZSysInput::GetGCEffectID(int, const char* name)
{
    if (!striwcmp(name, "lowbump"))
        return 1;
    if (!striwcmp(name, "mediumbump"))
        return 2;
    if (!striwcmp(name, "highbump"))
        return 3;
    if (!striwcmp(name, "lowrumble"))
        return 4;
    if (!striwcmp(name, "mediumrumble"))
        return 5;
    if (!striwcmp(name, "highrumble"))
        return 6;
    if (!striwcmp(name, "highlowbump"))
        return 7;
    return 0;
}

bool ZSysInput::StartGCEffect(int index, int effect)
{
    ZSysInputDeviceBase* device = GetDevice(ZSysInputDeviceBase::GAMECONTROL, index);
    if (device)
    {
        device->SetStatus(ZSysInputDeviceBase::StartRumble, &effect);
        return true;
    }
    return false;
}

bool ZSysInput::StartGCEffect(int index, int effect, float offset, float scale)
{
    ZSysInputDeviceBase* device = GetDevice(ZSysInputDeviceBase::GAMECONTROL, index);
    if (device)
    {
        SHapticsEffect data = { static_cast<unsigned int>(effect), offset, scale };
        device->SetStatus(ZSysInputDeviceBase::StartTimedRumble, &data);
        return true;
    }
    return false;
}

bool ZSysInput::StopAllGCEffects(int index)
{
    ZSysInputDeviceBase* device = GetDevice(ZSysInputDeviceBase::GAMECONTROL, index);
    if (device)
    {
        device->SetStatus(ZSysInputDeviceBase::StopRumble, 0);
        return true;
    }
    return false;
}

bool ZSysInput::AllowPauseRumble(int index, int allow)
{
    ZSysInputDeviceBase* device = GetDevice(ZSysInputDeviceBase::GAMECONTROL, index);
    if (device)
    {
        device->SetStatus(ZSysInputDeviceBase::AllowPausedRumble, &allow);
        return true;
    }
    return false;
}

bool ZSysInput::IsConnected(int index)
{
    ZSysInputDeviceBase* device = GetDevice(ZSysInputDeviceBase::GAMECONTROL, index);
    if (device)
    {
        bool connected = false;
        device->GetStatus(ZSysInputDeviceBase::Connected, &connected);
        return connected;
    }
    return false;
}

ZSysInputDeviceBase::ZSysInputDeviceBase(EInputDeviceType type)
{
    m_type = type;
    m_name = 0;
    m_enabled = false;
    m_acquired = false;
    m_device = this;
}

ZSysInputDeviceBase::~ZSysInputDeviceBase()
{
    if (m_name)
        delete[] m_name;
}

void ZSysInputDeviceBase::SetDeviceName(char* name)
{
    if (m_name)
        delete[] m_name;
    m_name = new char[strlen(name) + 1];
    strcpy(m_name, name);
}
