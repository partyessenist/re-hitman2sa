#include "engine/system/sysinput.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/reftab.h"
#include "engine/system/sysinterface.h"
#include "engine/system/_wintel/scankey.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define DIRECTINPUT_VERSION 0x0800
#include "third_party/dinput/diformat.h"
#include <string.h>

#include "engine/system/sysinputhaptics.h"
#include "engine/system/_wintel/p5bend.h"
#include "engine/system/_wintel/p5motion.h"
#include "engine/zstdlib/console.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/trigonometry.h"
#include <math.h>

// Windows device names provisional, based on the PS2 subclass and the
// WintelKeyboard, WintelMouse and WintelGameController strings.
#pragma pack(push, 1)
class ZSysInputWinDeviceKeyboard : public ZSysInputDeviceBase
{
public:
    explicit ZSysInputWinDeviceKeyboard(GUID guid);
    virtual bool Init(void* input);
    virtual bool Term();
    virtual bool Acquire();
    virtual bool Unacquire();
    virtual void Update();
    virtual void* GetDataPtr();

private:
    IDirectInputDevice8A* m_input;
    DIDEVICEOBJECTDATA m_events[20];
    GUID m_guid;
};

class ZSysInputWinDeviceMouse : public ZSysInputDeviceBase
{
public:
    explicit ZSysInputWinDeviceMouse(GUID guid);
    virtual bool Init(void* input);
    virtual bool Term();
    virtual bool Acquire();
    virtual bool Unacquire();
    virtual void Update();
    virtual void* GetDataPtr();

private:
    IDirectInputDevice8A* m_input;
    DIMOUSESTATE2 m_state;
    GUID m_guid;
    SMouse m_data;

    bool TryAcquire(unsigned int retries);
};

class ZSysInputWinDeviceGameControl : public ZSysInputDeviceBase
{
public:
    explicit ZSysInputWinDeviceGameControl(GUID guid);
    virtual ~ZSysInputWinDeviceGameControl();
    virtual bool Init(void* input);
    virtual bool Term();
    virtual bool Acquire();
    virtual bool Unacquire();
    virtual void Update();
    virtual void* GetDataPtr();
    virtual void GetStatus(unsigned int id, void* data);
    virtual void SetStatus(unsigned int id, void* data);
    virtual void SetVariable(unsigned int id, float value);
    virtual void GetVariable(unsigned int id, float* value);

private:
    IDirectInputDevice8A* m_input;
    DIDEVCAPS m_caps;
    SGameController m_data;
    GUID m_guid;
    float m_deadZone;
    float m_deadZoneScale;
    ZHapticsBase* m_haptics;

    HRESULT TryAcquire();
    void PostProcessCoords(float* x, float* y);
    float GetStatusAxis(unsigned int id);
    float GetStatusButton(unsigned int id);
    float GetStatusPOV(unsigned int id);
    float FilterDeadZone(float value);
    void SetDeadZone(float value);
};

class ZSysInputWinDeviceP5 : public ZSysInputDeviceBase
{
public:
    ZSysInputWinDeviceP5();
    virtual ~ZSysInputWinDeviceP5();
    virtual bool Init(void*);
    virtual bool Term();
    virtual bool Acquire();
    virtual bool Unacquire();
    virtual void Update();
    virtual void* GetDataPtr();
    virtual void SetGlove(CP5DLL* glove) { m_glove = glove; }

    P5InputData m_data;
    CP5DLL* m_glove;
    P5Settings m_settings;
};

#pragma pack(pop)

extern BOOL CALLBACK EnumerateInputDevices(const DIDEVICEINSTANCEA* instance, void* context);

// The earlier Windows keyboard conversion and five-sample mouse display
// use these buffers. Retail keeps only the frame-time and DirectInput stores.
// Names and unreferenced storage remain provisional.
float g_inputTime = 0.0f;
static BYTE g_keyState[256] = {0};
IDirectInput8A* g_directInput = 0;
static float g_mouseSamples[5][2] = {0};
static int g_nextSample = 0;

inline bool ZSysInputWin::HasP5()
{
    return m_hasP5;
}

ZSysInputWin::ZSysInputWin()
{
    g_pSysInput = this;
    m_directInput = 0;
    m_glove = 0;
    m_hasP5 = false;
    CreateDirectInput();
    m_p5Settings.menuSlowLR = -1.0f;
    m_p5Settings.menuSlowUD = -1.0f;
    m_p5Settings.zoomSlow = -1.0f;
    m_p5Settings.bendSensitivity[0] = -1.0f;
    m_p5Settings.bendSensitivity[1] = -1.0f;
    m_p5Settings.bendSensitivity[2] = -1.0f;
    m_p5Settings.bendSensitivity[3] = -1.0f;
    m_p5Settings.bendSensitivity[4] = -1.0f;
    m_p5Settings.acceleration = -1.0f;
    g_directInput = m_directInput;
    DetectDevices();
    InitDevices();
    ActivateDevices();
    m_recordTime = false;
    m_restoreStickyKeys = false;
    m_restoreKeyRepeat = false;
    DisableSystemKeys();
}

ZSysInputWin::~ZSysInputWin()
{
    g_pSysInput = 0;
    RestoreSystemKeys();
    TermDevices();
    ReleaseDirectInput();
    if (m_loadP5 && g_pSysInterface->m_enableP5)
        m_p5.P5_Close();
}

void ZSysInputWin::Shutdown()
{
    g_pSysInput = 0;
    RestoreSystemKeys();
}

bool ZSysInputWin::CreateDirectInput()
{
    if (FAILED(DirectInput8Create(g_pSysInterface->m_context,
        DIRECTINPUT_VERSION, IID_IDirectInput8A, (void**)&m_directInput, 0)))
    {
        ReleaseDirectInput();
        return false;
    }
    g_directInput = m_directInput;
    return true;
}

void ZSysInputWin::ReleaseDirectInput()
{
    if (m_directInput)
    {
        m_directInput->Release();
        m_directInput = 0;
    }
}

void ZSysInputWin::DetectDevices()
{
    if (m_directInput)
    {
        m_directInput->EnumDevices(DI8DEVCLASS_ALL, EnumerateInputDevices,
                                       m_devices, DIEDFL_ALLDEVICES);
        SortDevices();
    }
}

void ZSysInputWin::InitP5()
{
    if (m_hasP5)
        return;
    m_loadP5 = g_pSysInterface->m_enableP5;
    if (m_loadP5)
        m_loadP5 = LoadLibraryA("P5DLL.dll") != 0;
    if (!m_loadP5 || !g_pSysInterface->m_enableP5)
        return;
    m_hasP5 = m_p5.P5_Init() != 0;
    if (!m_hasP5)
        return;

    m_glove = new ZSysInputWinDeviceP5;
    m_devices->Add((unsigned int)m_glove);
    m_glove->SetDeviceName("P5Device");
    m_p5.P5_SetMouseState(0, 0);
    m_glove->SetGlove(&m_p5);
    P5InitMotion(&m_p5, 0);
    P5InitBend(&m_p5, 0);
    P5SetAxis(-1, 1, 1);
    P5SetBounds(0, g_pSysInterface->m_displayWidth, 0,
                g_pSysInterface->m_displayHeight, 0, 2000);
    if (m_p5Settings.menuSlowLR > 0.0f)
        m_glove->m_settings.menuSlowLR = m_p5Settings.menuSlowLR;
    if (m_p5Settings.menuSlowUD > 0.0f)
        m_glove->m_settings.menuSlowUD = m_p5Settings.menuSlowUD;
    if (m_p5Settings.zoomSlow > 0.0f)
        m_glove->m_settings.zoomSlow = m_p5Settings.zoomSlow;
    if (m_p5Settings.bendSensitivity[0] > 0.0f)
        m_glove->m_settings.bendSensitivity[0] = m_p5Settings.bendSensitivity[0];
    if (m_p5Settings.bendSensitivity[1] > 0.0f)
        m_glove->m_settings.bendSensitivity[1] = m_p5Settings.bendSensitivity[1];
    if (m_p5Settings.bendSensitivity[2] > 0.0f)
        m_glove->m_settings.bendSensitivity[2] = m_p5Settings.bendSensitivity[2];
    if (m_p5Settings.bendSensitivity[3] > 0.0f)
        m_glove->m_settings.bendSensitivity[3] = m_p5Settings.bendSensitivity[3];
    if (m_p5Settings.bendSensitivity[4] > 0.0f)
        m_glove->m_settings.bendSensitivity[4] = m_p5Settings.bendSensitivity[4];
    if (m_p5Settings.acceleration > 0.0f)
        m_glove->m_settings.acceleration = m_p5Settings.acceleration;
    m_glove->Init(0);
}

static inline BOOL RecordInputDevice(ZSysInputDeviceBase* device, const DIDEVICEINSTANCEA* instance, void* context)
{
    ((REFTAB*)context)->Add((unsigned int)device);
    device->SetDeviceName((char*)instance->tszProductName);
    return DIENUM_CONTINUE;
}

BOOL CALLBACK EnumerateInputDevices(const DIDEVICEINSTANCEA* instance, void* context)
{
    if (!(instance->dwDevType & DIDEVTYPE_HID))
    {
        switch (instance->dwDevType & 0xff)
        {
        case DI8DEVTYPE_GAMEPAD:
            return RecordInputDevice(new ZSysInputWinDeviceGameControl(instance->guidInstance),
                                     instance, context);
        case DI8DEVTYPE_KEYBOARD:
            return RecordInputDevice(new ZSysInputWinDeviceKeyboard(instance->guidInstance),
                                     instance, context);
        case DI8DEVTYPE_MOUSE:
            return RecordInputDevice(new ZSysInputWinDeviceMouse(instance->guidInstance),
                                     instance, context);
        }
    }
    else
    {
        // The two HID subtypes have separate allocation and unwind sites.
        switch (GET_DIDEVICE_SUBTYPE(instance->dwDevType))
        {
        case DI8DEVTYPEGAMEPAD_LIMITED:
            return RecordInputDevice(new ZSysInputWinDeviceGameControl(instance->guidInstance),
                                     instance, context);
        case DI8DEVTYPEGAMEPAD_STANDARD:
            return RecordInputDevice(new ZSysInputWinDeviceGameControl(instance->guidInstance),
                                     instance, context);
        }
    }
    return DIENUM_CONTINUE;
}

void ZSysInputWin::InitDevices()
{
    if (m_devices)
    {
        RefRun it;
        m_devices->RunInitNxtRef(&it);
        ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        while (it._RunPtr)
        {
            device->Init(m_directInput);
            device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        }
    }
    ActivateDevices();
}

void ZSysInputWin::ActivateDevices()
{
    if (m_devices)
    {
        RefRun it;
        m_devices->RunInitNxtRef(&it);
        ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        while (it._RunPtr)
        {
            if (device->IsDeviceType(ZSysInputDeviceBase::KEYBOARD))
                device->m_enabled = g_pSysInterface->m_useDirectInputKeyboard;
            if (device->IsDeviceType(ZSysInputDeviceBase::MOUSE))
                device->m_enabled = g_pSysInterface->m_useDirectInputMouse;
            if (device->IsDeviceType(ZSysInputDeviceBase::GAMECONTROL))
                device->m_enabled = g_pSysInterface->m_useGameController;
            device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        }
    }
}

void ZSysInputWin::TermDevices()
{
    ZSysInput::TermDevices();
    if (m_loadP5 && g_pSysInterface->m_enableP5 && m_hasP5)
    {
        m_p5.P5_SetMouseState(0, 1);
        m_glove = 0;
    }
}

void ZSysInputWin::AcquireDevices()
{
    ZSysInput::AcquireDevices();
    DisableSystemKeys();
}

void ZSysInputWin::UnacquireDevices()
{
    ZSysInput::UnacquireDevices();
    RestoreSystemKeys();
}

void ZSysInputWin::Update()
{
    if (m_devices)
    {
        RefRun it;
        m_devices->RunInitNxtRef(&it);
        ZSysInputDeviceBase* device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        while (it._RunPtr)
        {
            device->Update();
            device = (ZSysInputDeviceBase*)m_devices->RunNxtRef(&it);
        }
    }
    ZSysInput::Update();
    UpdateMouseButtons();
    UpdateFrameRate();
}

BOOL CALLBACK SetAxisRange(const DIDEVICEOBJECTINSTANCEA* axis, void* context)
{
    IDirectInputDevice8A* device = (IDirectInputDevice8A*)context;
    DIPROPRANGE range;
    range.diph.dwSize = sizeof(range);
    range.diph.dwHeaderSize = sizeof(range.diph);
    range.diph.dwObj = axis->dwType;
    range.diph.dwHow = DIPH_BYID;
    range.lMin = -999;
    range.lMax = 999;
    return SUCCEEDED(device->SetProperty(DIPROP_RANGE, &range.diph));
}

void ZSysInputWin::UpdateMouseButtons()
{
    if (!g_pSysInterface->m_useDirectInputMouse || HasP5())
        return;

    SMouse* mouse = GetMouseInput(0);
    if (!mouse)
        return;

    if (mouse->m_bMouseButtons[0])
        SetMouseButtonDown(VK_LBUTTON, LeftButtonScan);
    else
    {
        SetMouseButtonUp(VK_LBUTTON, LeftButtonScan);
        ClearMouseDoubleClick();
    }
    if (mouse->m_bMouseButtons[1])
        SetMouseButtonDown(VK_RBUTTON, RightButtonScan);
    else
        SetMouseButtonUp(VK_RBUTTON, RightButtonScan);
    if (mouse->m_bMouseButtons[2])
        SetMouseButtonDown(VK_MBUTTON, MiddleButtonScan);
    else
        SetMouseButtonUp(VK_MBUTTON, MiddleButtonScan);
}

void ZSysInputWin::UpdateFrameRate()
{
    if (m_recordTime)
    {
        float seconds = g_pSysInterface->m_frameDelta;
        g_pSysInterface->m_mouseDelta[0] = 1.0f / seconds;
        g_inputTime = g_pSysInterface->m_frameTime.secs / 1024.0f;
    }
}

P5InputData* ZSysInputWin::GetP5Input()
{
    if (!m_glove)
        return 0;
    return static_cast<P5InputData*>(m_glove->GetDataPtr());
}

void ZSysInputWin::SetP5Option(const char* name, float value)
{
    if (!strcmp(name, "MENU_SLOW_LR"))
        m_p5Settings.menuSlowLR = value;
    else if (!strcmp(name, "MENU_SLOW_UD"))
        m_p5Settings.menuSlowUD = value;
    else if (!strcmp(name, "ZOOM_SLOW"))
        m_p5Settings.zoomSlow = value;
    else if (!strcmp(name, "BENDSENSITIVITY0"))
        m_p5Settings.bendSensitivity[0] = value;
    else if (!strcmp(name, "BENDSENSITIVITY1"))
        m_p5Settings.bendSensitivity[1] = value;
    else if (!strcmp(name, "BENDSENSITIVITY2"))
        m_p5Settings.bendSensitivity[2] = value;
    else if (!strcmp(name, "BENDSENSITIVITY3"))
        m_p5Settings.bendSensitivity[3] = value;
    else if (!strcmp(name, "BENDSENSITIVITY4"))
        m_p5Settings.bendSensitivity[4] = value;
    else if (!strcmp(name, "ACCELERATION"))
        m_p5Settings.acceleration = value;
}

void ZSysInputWin::DisableSystemKeys()
{
    if (!m_restoreStickyKeys)
    {
        m_stickyKeys.size = sizeof(STICKYKEYS);
        SystemParametersInfo(SPI_GETSTICKYKEYS, sizeof(STICKYKEYS), &m_stickyKeys, 0);
        if (m_stickyKeys.flags & SKF_STICKYKEYSON)
        {
            m_restoreStickyKeys = true;
            StickyKeys keys;
            keys.size = m_stickyKeys.size;
            keys.flags = m_stickyKeys.flags & ~SKF_STICKYKEYSON;
            SystemParametersInfo(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &keys, 0);
        }
    }
    if (!m_restoreKeyRepeat)
    {
        SystemParametersInfo(SPI_GETKEYBOARDSPEED, 0, &m_keyRepeat, 0);
        if (m_keyRepeat > 0)
        {
            SystemParametersInfo(SPI_SETKEYBOARDSPEED, 0, 0, 0);
            m_restoreKeyRepeat = true;
        }
    }
}

void ZSysInputWin::RestoreSystemKeys()
{
    if (m_restoreStickyKeys)
    {
        SystemParametersInfo(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &m_stickyKeys, 0);
        m_restoreStickyKeys = false;
    }
    if (m_restoreKeyRepeat)
    {
        SystemParametersInfo(SPI_SETKEYBOARDSPEED, m_keyRepeat, 0, 0);
        m_restoreKeyRepeat = false;
    }
}

static inline bool ReleaseDevice(IDirectInputDevice8A*& input)
{
    if (input)
    {
        input->Release();
        input = 0;
    }
    return true;
}

static inline bool AcquireDevice(IDirectInputDevice8A*& input, bool& acquired)
{
    if (!input)
        return false;
    HRESULT result;
    do
        result = input->Acquire();
    while (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED);
    acquired = true;
    return true;
}

static inline bool UnacquireDevice(IDirectInputDevice8A* input, bool& acquired)
{
    if (input)
        input->Unacquire();
    acquired = false;
    return true;
}

ZSysInputWinDeviceKeyboard::ZSysInputWinDeviceKeyboard(GUID guid)
    : ZSysInputDeviceBase(KEYBOARD)
{
    SetDeviceName("WintelKeyboard");
    m_guid = guid;
}

bool ZSysInputWinDeviceKeyboard::Init(void* input)
{
    IDirectInput8A* directInput = (IDirectInput8A*)input;
    if (directInput->CreateDevice(m_guid, &m_input, 0) != DI_OK)
        return false;
    if (m_input->SetDataFormat(&DIKeyboard.format) != DI_OK)
        return false;
    if (m_input->SetCooperativeLevel(g_pSysInterface->m_window,
            DISCL_FOREGROUND | DISCL_NONEXCLUSIVE) != DI_OK)
        return false;

    DIPROPDWORD data;
    data.diph.dwSize = sizeof(data);
    data.diph.dwHeaderSize = sizeof(data.diph);
    data.diph.dwObj = 0;
    data.diph.dwHow = DIPH_DEVICE;
    data.dwData = 20;
    if (m_input->SetProperty(DIPROP_BUFFERSIZE, &data.diph) != DI_OK)
        return false;
    if (m_input)
        Acquire();
    return true;
}

bool ZSysInputWinDeviceKeyboard::Term()
{
    if (m_input)
        m_input->Unacquire();
    return ReleaseDevice(m_input);
}

bool ZSysInputWinDeviceKeyboard::Acquire()
{
    return AcquireDevice(m_input, m_acquired);
}

bool ZSysInputWinDeviceKeyboard::Unacquire()
{
    return UnacquireDevice(m_input, m_acquired);
}

void ZSysInputWinDeviceKeyboard::Update()
{
    if (!m_enabled || !m_acquired)
        return;
    CConsole* console = g_pSysInterface->GetConsole();
    if (console && console->IsActive())
        return;

    DWORD count = 20;
    HRESULT result = m_input->GetDeviceData(sizeof(m_events[0]), m_events, &count, 0);
    if (result != DI_OK)
    {
        if (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED)
        {
            m_acquired = false;
            do
                result = m_input->Acquire();
            while (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED);
            m_acquired = true;
        }
        return;
    }
    // Collapse the synthetic left-Control event for AltGr.
    if (count == 2 && m_events[0].dwOfs == DIK_LCONTROL && m_events[1].dwOfs == DIK_RMENU)
    {
        count = 1;
        m_events[0].dwData = m_events[1].dwData;
        m_events[0].dwOfs = DIK_RMENU;
    }

    for (DWORD i = 0; i < count; ++i)
    {
        if (m_events[i].dwData & 0x80)
        {
            g_pSysInterface->m_scanKeys[m_events[i].dwOfs].flags.bKeyDown = true;
            SetScanKeyTap(m_events[i].dwOfs);
            if (g_pSysInterface->m_frameTime.secs -
                TIMETYPE::FromSeconds(g_pSysInterface->m_scanKeys[m_events[i].dwOfs].dKeyLastTappedTime).secs < 256)
                g_pSysInterface->m_scanKeys[m_events[i].dwOfs].flags.bDoubleClick = true;
            else
                g_pSysInterface->m_scanKeys[m_events[i].dwOfs].flags.bDoubleClick = false;
        }
        else
        {
            g_pSysInterface->m_scanKeys[m_events[i].dwOfs].flags.bKeyDown = false;
            g_pSysInterface->m_scanKeys[m_events[i].dwOfs].flags.bKeyDownTap = false;
        }
        g_pSysInterface->m_scanKeys[m_events[i].dwOfs].dKeyLastTappedTime =
            g_pSysInterface->m_frameTime.secs / 1024.0f;
    }
}

void* ZSysInputWinDeviceKeyboard::GetDataPtr()
{
    return m_events;
}

ZSysInputWinDeviceMouse::ZSysInputWinDeviceMouse(GUID guid)
    : ZSysInputDeviceBase(MOUSE)
{
    m_input = 0;
    m_data.m_iMouseX = 0.0f;
    m_data.m_iMouseY = 0.0f;
    m_data.m_iMouseWheel = 0.0f;
    memset(m_data.m_bMouseButtons, 0, sizeof(m_data.m_bMouseButtons));
    m_guid = guid;
    SetDeviceName("WintelMouse");
}

bool ZSysInputWinDeviceMouse::Init(void* input)
{
    IDirectInput8A* directInput = (IDirectInput8A*)input;
    if (directInput->CreateDevice(m_guid, &m_input, 0) != DI_OK)
        return false;
    if (m_input->SetDataFormat(&DIMouse2.format) != DI_OK)
        return false;
    if (m_input->SetCooperativeLevel(g_pSysInterface->m_window,
            DISCL_FOREGROUND | DISCL_EXCLUSIVE) != DI_OK)
        return false;
    return true;
}

bool ZSysInputWinDeviceMouse::Term()
{
    Unacquire();
    return ReleaseDevice(m_input);
}

bool ZSysInputWinDeviceMouse::Acquire()
{
    return AcquireDevice(m_input, m_acquired);
}

bool ZSysInputWinDeviceMouse::TryAcquire(unsigned int retries)
{
    if (!m_input)
        return false;
    HRESULT result;
    do
        result = m_input->Acquire();
    while ((result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED) && retries-- > 0);
    if (result != DIERR_INPUTLOST && result != DIERR_NOTACQUIRED)
        m_acquired = true;
    return true;
}

bool ZSysInputWinDeviceMouse::Unacquire()
{
    return UnacquireDevice(m_input, m_acquired);
}

void ZSysInputWinDeviceMouse::Update()
{
    if (!m_enabled)
        return;
    if (!m_acquired)
    {
        TryAcquire(10);
        return;
    }
    if (!m_input)
        return;

    memset(&m_state, 0, sizeof(m_state));
    if (m_input->GetDeviceState(sizeof(m_state), &m_state) != DI_OK)
    {
        m_acquired = false;
        HRESULT result;
        do
            result = m_input->Acquire();
        while (result != DI_OK && result != DIERR_OTHERAPPHASPRIO);
        m_acquired = true;
        return;
    }

    m_data.m_iMouseX = (float)m_state.lX;
    m_data.m_iMouseY = (float)m_state.lY;
    m_data.m_iMouseWheel = (float)m_state.lZ;
    for (int i = 0; i < 4; ++i)
        m_data.m_bMouseButtons[i] = m_state.rgbButtons[i] != 0;

    g_pSysInterface->m_mouseDelta[0] = m_data.m_iMouseX;
    g_pSysInterface->m_mouseDelta[1] = m_data.m_iMouseY;
    g_pSysInterface->m_mouseDelta[2] = m_data.m_iMouseWheel;
    g_pSysInterface->m_mousePosition[0] += m_data.m_iMouseX;
    g_pSysInterface->m_mousePosition[1] += m_data.m_iMouseY;
    g_pSysInterface->m_mousePosition[2] += m_data.m_iMouseWheel;
}

void* ZSysInputWinDeviceMouse::GetDataPtr()
{
    return &m_data;
}

ZSysInputWinDeviceGameControl::ZSysInputWinDeviceGameControl(GUID guid)
    : ZSysInputDeviceBase(GAMECONTROL)
{
    SetDeviceName("WintelGameController");
    m_guid = guid;
    for (int i = 0; i < 2; ++i)
    {
        m_data.m_fX[i] = 0.0f;
        m_data.m_fY[i] = 0.0f;
        m_data.m_fZ[i] = 0.0f;
    }
    // This read precedes GetCapabilities in the Windows constructor.
    m_data.m_iNumberOfPOV = m_caps.dwPOVs;
    if (m_data.m_iNumberOfPOV > 2)
        m_data.m_iNumberOfPOV = 2;
    for (i = 0; i < 2; ++i)
        m_data.m_fPOV[i] = 0.0f;
    for (i = 0; i < 16; ++i)
        m_data.m_bButton[i] = 0.0f;
    SetDeadZone(0.3f);
    m_haptics = new ZHapticsBase(this);
}

ZSysInputWinDeviceGameControl::~ZSysInputWinDeviceGameControl()
{
    if (m_haptics)
        delete m_haptics;
}

bool ZSysInputWinDeviceGameControl::Init(void* input)
{
    m_haptics->Init(0);
    m_input = 0;
    IDirectInput8A* directInput = (IDirectInput8A*)input;
    if (FAILED(directInput->CreateDevice(m_guid, &m_input, 0)))
        return false;
    if (!m_input)
        return false;
    if (FAILED(m_input->SetDataFormat(&DIJoystick2.format)))
        return false;
    if (FAILED(m_input->SetCooperativeLevel(g_pSysInterface->m_window,
            DISCL_FOREGROUND | DISCL_EXCLUSIVE)))
        return false;
    m_caps.dwSize = sizeof(m_caps);
    m_input->GetCapabilities(&m_caps);
    m_data.m_iNumberOfAxis = m_caps.dwAxes / 2;
    if (m_data.m_iNumberOfAxis > 2)
        m_data.m_iNumberOfAxis = 2;
    if (FAILED(m_input->EnumObjects(SetAxisRange, m_input, DIDFT_AXIS)))
        return false;
    m_data.m_iNumberOfButtons = m_caps.dwButtons;
    if (m_data.m_iNumberOfButtons > 16)
        m_data.m_iNumberOfButtons = 16;
    if (TryAcquire() != DI_OK)
        return false;
    m_enabled = true;
    return true;
}

bool ZSysInputWinDeviceGameControl::Term()
{
    if (m_input)
        m_input->Unacquire();
    return ReleaseDevice(m_input);
}

bool ZSysInputWinDeviceGameControl::Acquire()
{
    if (!m_input)
        return false;
    m_input->Acquire();
    m_acquired = true;
    return true;
}

HRESULT ZSysInputWinDeviceGameControl::TryAcquire()
{
    if (!m_input)
        return DI_OK;
    HRESULT result = m_input->Acquire();
    if (result == DI_OK)
        m_acquired = true;
    else
        m_acquired = false;
    return result;
}

bool ZSysInputWinDeviceGameControl::Unacquire()
{
    if (!m_input)
        return false;
    m_input->Unacquire();
    m_acquired = false;
    return true;
}

void ZSysInputWinDeviceGameControl::Update()
{
    if (!m_enabled || !m_acquired || !m_input)
        return;
    HRESULT result = m_input->Poll();
    if (FAILED(result))
    {
        m_acquired = false;
        if (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED)
        {
            do
                result = TryAcquire();
            while (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED);
            m_acquired = true;
        }
        return;
    }

    DIJOYSTATE2 state;
    if (m_input->GetDeviceState(sizeof(state), &state) != DI_OK)
        return;

    m_data.m_fX[0] = state.lX / 999.0f;
    m_data.m_fY[0] = state.lY / 999.0f;
    PostProcessCoords(&m_data.m_fX[0], &m_data.m_fY[0]);
    m_data.m_fX[1] = state.lZ / 999.0f;
    m_data.m_fY[1] = state.lRz / 999.0f;
    PostProcessCoords(&m_data.m_fX[1], &m_data.m_fY[1]);
    if (g_pSysInput->m_gamepadFlags & 1)
    {
        float temp = m_data.m_fX[1];
        m_data.m_fX[1] = m_data.m_fY[1];
        m_data.m_fY[1] = temp;
    }

    for (int i = 0; i < m_data.m_iNumberOfPOV; ++i)
    {
        int pov = state.rgdwPOV[i];
        if (pov == -1)
            m_data.m_fPOV[i] = -1.0f;
        else
            m_data.m_fPOV[i] = pov * 0.01f;
    }
    for (i = 0; i < m_data.m_iNumberOfButtons; ++i)
        m_data.m_bButton[i] = (float)(bool)state.rgbButtons[i];

    if (g_pSysInput->m_gamepadFlags & 1)
    {
        bool temp = m_data.m_bButton[10] != 0.0f;
        m_data.m_bButton[10] = m_data.m_bButton[11];
        m_data.m_bButton[11] = m_data.m_bButton[9];
        m_data.m_bButton[9] = (float)temp;
    }
    m_haptics->Update(0);
}

void ZSysInputWinDeviceGameControl::PostProcessCoords(float* x, float* y)
{
    float magnitude = fast_sqr(*x * *x + *y * *y);
    if (magnitude < m_deadZone)
    {
        *x = 0.0f;
        *y = 0.0f;
        return;
    }
    float reciprocal = 1.0f / magnitude;
    float angle = (float)atan2(*x * reciprocal, *y * reciprocal);
    if (magnitude > 1.0f)
        magnitude = 1.0f;
    magnitude = (magnitude - m_deadZone) * m_deadZoneScale;
    *x = fast_sin(angle) * magnitude;
    *y = fast_cos(angle) * magnitude;
}

#include "engine/zstdlib/trigonometry_sqrt.inl"

void* ZSysInputWinDeviceGameControl::GetDataPtr()
{
    return &m_data;
}

void ZSysInputWinDeviceGameControl::SetStatus(unsigned int id, void* data)
{
    // Windows passes the pointer bits for the simple effect. The PS2
    // device dereferences the same argument before calling StartEffect.
    if (id == ZSysInputDeviceBase::StartRumble)
        m_haptics->StartEffect((unsigned int)data, 0.0f, 1.0f);
    else if (id == ZSysInputDeviceBase::StartTimedRumble)
    {
        const SHapticsEffect* effect = static_cast<const SHapticsEffect*>(data);
        m_haptics->StartEffect(effect->iEffectID, effect->fOffset, effect->fScale);
    }
    else if (id == ZSysInputDeviceBase::RumbleLeft || id == ZSysInputDeviceBase::RumbleRight)
        return;
    else if (id == ZSysInputDeviceBase::StopRumble)
        m_haptics->StopEffects();
    else if (id == ZSysInputDeviceBase::AllowPausedRumble)
        m_haptics->AllowPauseRumble(data != 0);
}

void ZSysInputWinDeviceGameControl::GetStatus(unsigned int id, void* data)
{
    if ((id >> 16) == 1)
        *(float*)data = GetStatusAxis(id);
    else if ((id >> 16) == 2)
        *(float*)data = GetStatusButton((unsigned short)id);
    else if ((id >> 16) == 3)
        *(float*)data = GetStatusPOV((unsigned short)id);
}

float ZSysInputWinDeviceGameControl::GetStatusAxis(unsigned int id)
{
    int stick;
    if (id > 0x10002)
    {
        id -= 3;
        stick = 1;
    }
    else
        stick = 0;
    if (id == 0x10000)
        return m_data.m_fX[stick];
    if (id == 0x10001)
        return m_data.m_fY[stick];
    return m_data.m_fZ[stick];
}

float ZSysInputWinDeviceGameControl::GetStatusButton(unsigned int id)
{
    // The Windows button and POV guards use inclusive upper limits.
    if (id > 16)
        return 0.0f;
    return m_data.m_bButton[id];
}

float ZSysInputWinDeviceGameControl::GetStatusPOV(unsigned int id)
{
    if (id > 2)
        return 0.0f;
    return m_data.m_fPOV[id];
}

float ZSysInputWinDeviceGameControl::FilterDeadZone(float value)
{
    if (value < -m_deadZone)
        return (value + m_deadZone) * m_deadZoneScale;
    if (value >= m_deadZone)
        return (value - m_deadZone) * m_deadZoneScale;
    return 0.0f;
}

void ZSysInputWinDeviceGameControl::SetDeadZone(float value)
{
    m_deadZone = value;
    m_deadZoneScale = 1.0f / (1.0f - value);
}

void ZSysInputWinDeviceGameControl::SetVariable(unsigned int id, float value)
{
    if (id == 1)
        SetDeadZone(value);
}

void ZSysInputWinDeviceGameControl::GetVariable(unsigned int id, float* value)
{
    if (id == 1)
        *value = m_deadZone;
    else
        *value = 0.0f;
}

ZSysInputWinDeviceP5::ZSysInputWinDeviceP5()
    : ZSysInputDeviceBase(GAMECONTROL)
{
    m_settings.menuSlowLR = 10.0f;
    m_settings.menuSlowUD = 30.0f;
    m_settings.zoomSlow = 5.0f;
    m_settings.acceleration = 1.0f;
    m_settings.bendSensitivity[0] = 1.0f;
    m_settings.bendSensitivity[1] = 1.0f;
    m_settings.bendSensitivity[2] = 1.0f;
    m_settings.bendSensitivity[3] = 1.0f;
    m_settings.bendSensitivity[4] = 1.0f;
}

ZSysInputWinDeviceP5::~ZSysInputWinDeviceP5()
{
}

bool ZSysInputWinDeviceP5::Init(void*)
{
    P5SetSensitivity(0, (unsigned char)m_settings.bendSensitivity[0]);
    P5SetSensitivity(1, (unsigned char)m_settings.bendSensitivity[1]);
    P5SetSensitivity(2, (unsigned char)m_settings.bendSensitivity[2]);
    P5SetSensitivity(3, (unsigned char)m_settings.bendSensitivity[3]);
    P5SetSensitivity(4, (unsigned char)m_settings.bendSensitivity[4]);
    return true;
}

bool ZSysInputWinDeviceP5::Term()
{
    return true;
}

bool ZSysInputWinDeviceP5::Acquire()
{
    return true;
}

bool ZSysInputWinDeviceP5::Unacquire()
{
    return true;
}

void* ZSysInputWinDeviceP5::GetDataPtr()
{
    return &m_data;
}

void ZSysInputWinDeviceP5::Update()
{
    if (!m_glove->m_data)
        return;
    P5UpdateMotion();
    P5UpdateBend();

    m_data.position[0] = (int)(g_p5Position[0] * m_settings.acceleration);
    m_data.position[1] = (int)(g_p5Position[1] * m_settings.acceleration);
    m_data.position[2] = (int)(g_p5Position[2] * m_settings.acceleration);
    m_data.delta[0] = g_p5Delta[0] * m_settings.acceleration;
    m_data.delta[1] = g_p5Delta[1] * m_settings.acceleration;
    m_data.delta[2] = g_p5Delta[2] * m_settings.acceleration;
    m_data.yawAbs = g_p5YawAbs;
    m_data.pitchAbs = g_p5PitchAbs;
    m_data.rollAbs = g_p5RollAbs;
    m_data.yawRel = g_p5YawRel;
    m_data.pitchRel = g_p5PitchRel;
    m_data.rollRel = g_p5RollRel;

    for (int i = 0; i < 5; ++i)
    {
        m_data.bent[i] = g_p5Bent[i];
        m_data.pressed[i] = g_p5FingerChange[i] > 0 ? true : false;
        m_data.sensitivity[i] = g_p5Sensitivity[i];
    }
    for (i = 0; i < 4; ++i)
        m_data.buttons[i] = m_glove->m_data->buttons[i];
    ++m_data.frame;

    // The Windows implementation builds button combinations from the five
    // finger states, with separate menu and zoom repeat rates.
    m_data.clutch =
        g_p5Bent[3] && g_p5Bent[4] && !g_p5Bent[0] && !g_p5Bent[1] && !g_p5Bent[2] ? true : false;
    m_data.leanLeft = g_p5RotationDirection[2] < 0.0f ? true : false;
    m_data.leanRight = g_p5RotationDirection[2] > 0.0f ? true : false;
    m_data.leanLeftShoot = g_p5RotationDirection[2] < 0.0f && g_p5Bent[1] ? true : false;
    m_data.leanRightShoot = g_p5RotationDirection[2] > 0.0f && g_p5Bent[1] ? true : false;
    m_data.menuUp =
        g_p5Direction[1] < 0.0f && !m_data.clutch && m_data.frame % (int)m_settings.menuSlowUD == 0 ? true : false;
    m_data.menuDown =
        g_p5Direction[1] > 0.0f && !m_data.clutch && m_data.frame % (int)m_settings.menuSlowUD == 0 ? true : false;
    m_data.menuLeft =
        g_p5Direction[0] < 0.0f && !m_data.clutch && m_data.frame % (int)m_settings.menuSlowLR == 0 ? true : false;
    m_data.menuRight =
        g_p5Direction[0] > 0.0f && !m_data.clutch && m_data.frame % (int)m_settings.menuSlowLR == 0 ? true : false;
    m_data.zoomIn =
        g_p5Direction[2] < 0.0f && m_data.clutch && m_data.frame % (int)m_settings.zoomSlow == 0 ? true : false;
    m_data.zoomOut =
        g_p5Direction[2] > 0.0f && m_data.clutch && m_data.frame % (int)m_settings.zoomSlow == 0 ? true : false;
    m_data.menuMode =
        !g_p5Bent[1] && !g_p5Bent[2] && g_p5Bent[0] && g_p5Bent[3] && g_p5Bent[4] ? true : false;
    m_data.yawLeft = g_p5RotationDirection[0] < 0.0f ? true : false;
    m_data.yawRight = g_p5RotationDirection[0] > 0.0f ? true : false;
    m_data.pitchUp = g_p5RotationDirection[1] < 0.0f ? true : false;
    m_data.pitchDown = g_p5RotationDirection[1] > 0.0f ? true : false;
    m_data.action[0] =
        !g_p5Bent[0] && !g_p5Bent[1] && g_p5Bent[2] && g_p5Bent[3] && g_p5Bent[4] ? true : false;
    m_data.action[1] =
        !g_p5Bent[0] && g_p5Bent[1] && g_p5Bent[2] && g_p5Bent[3] && g_p5Bent[4] ? true : false;
    m_data.exclusiveClick[0] =
        g_p5Bent[0] && !g_p5Bent[1] && !g_p5Bent[2] && !g_p5Bent[3] && !g_p5Bent[4] ? true : false;
    m_data.exclusiveClick[1] =
        g_p5Bent[1] && !g_p5Bent[0] && !g_p5Bent[2] && !g_p5Bent[3] && !g_p5Bent[4] ? true : false;
    m_data.exclusiveClick[2] =
        g_p5Bent[2] && !g_p5Bent[0] && !g_p5Bent[1] && !g_p5Bent[3] && !g_p5Bent[4] ? true : false;
    m_data.exclusiveClick[3] =
        g_p5Bent[3] && !g_p5Bent[0] && !g_p5Bent[1] && !g_p5Bent[2] && !g_p5Bent[4] ? true : false;
    m_data.exclusiveClick[4] =
        g_p5Bent[4] && !g_p5Bent[0] && !g_p5Bent[1] && !g_p5Bent[2] && !g_p5Bent[3] ? true : false;
    g_pSysInterface->m_mousePosition[0] += g_p5Delta[0] * m_settings.acceleration;
    g_pSysInterface->m_mousePosition[1] += g_p5Delta[1] * m_settings.acceleration;
    g_pSysInterface->m_keys[VK_LBUTTON].flags.bKeyDown = g_p5FingerChange[1] > 0;
    g_pSysInterface->m_keys[VK_LBUTTON].flags.bKeyDownTap = g_p5FingerChange[1] > 0;
}
