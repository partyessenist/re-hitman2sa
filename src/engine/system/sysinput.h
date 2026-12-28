#ifndef REH2_SYSINPUT_H
#define REH2_SYSINPUT_H

class REFTAB;

#pragma pack(push, 1)
struct SMouse
{
    float m_iMouseX;
    float m_iMouseY;
    float m_iMouseWheel;
    bool m_bMouseButtons[4];
};

struct SGameController
{
    float m_fX[2];
    float m_fY[2];
    float m_fZ[2];
    float m_fPOV[2];
    float m_bButton[16];
    int m_iNumberOfAxis;
    int m_iNumberOfPOV;
    int m_iNumberOfButtons;
};

struct SHapticsEffect
{
    unsigned int iEffectID;
    float fOffset;
    float fScale;
};

// PS2 sysinput.h supplies the class and device-method names. The device
// fields, Status names, return types and access are provisional.
class ZSysInputDeviceBase
{
public:
    enum EInputDeviceType { KEYBOARD, MOUSE, GAMECONTROL, FORCEFEEDBACK };

    enum Status
    {
        StartRumble = 0x40000, StartTimedRumble, RumbleLeft, RumbleRight,
        StopRumble, AllowPausedRumble, Connected = 0x50000
    };

    explicit ZSysInputDeviceBase(EInputDeviceType type);
    virtual ~ZSysInputDeviceBase();
    virtual bool Init(void*) = 0;
    virtual bool Term() = 0;
    virtual bool Acquire() = 0;
    virtual bool Unacquire() = 0;
    virtual void Update() = 0;
    virtual void GetStatus(unsigned int, void*) {}
    virtual void SetStatus(unsigned int, void*) {}
    virtual void* GetDataPtr() = 0;
    virtual void SetVariable(unsigned int, float) {}
    virtual void GetVariable(unsigned int, float* value) { *value = 0.0f; }
    virtual float GetNodeValue(unsigned int) { return 0.0f; }
    virtual unsigned int GetNumberOfNodes() { return 0; }

    bool IsDeviceType(EInputDeviceType type) { return m_type == type; }
    void SetDeviceName(char* name);
    EInputDeviceType m_type;
    char* m_name;
    ZSysInputDeviceBase* m_device;
    bool m_enabled;
    bool m_acquired;
};

struct P5InputData;

class ZSysInput
{
public:
    ZSysInput();
    virtual ~ZSysInput();
    virtual void DetectDevices() = 0;
    virtual void InitDevices() = 0;
    virtual void ActivateDevices();
    virtual void DeactivateDevices();
    virtual void TermDevices();
    virtual void AcquireDevices();
    virtual void UnacquireDevices();
    virtual void SortDevices();
    virtual void Update();
    // The Windows table adds slots +28, +30, +34 and +38.
    virtual void Shutdown() {}
    virtual SGameController* GetGameControllerInput(unsigned int);
    // Windows callers use the same record as ZSysInputWinDeviceP5.
    virtual P5InputData* GetP5Input() { return 0; }
    virtual bool HasP5() { return false; }
    virtual void SetP5Option(const char*, float) {}
    virtual void GetPosition(float*);
    virtual void GetPositionV2(float*);
    virtual bool StartGCEffect(int device, int effect);
    virtual bool StartGCEffect(int device, int effect, float, float);
    virtual bool StopAllGCEffects(int device);
    virtual int GetGCEffectID(int device, const char* name);
    virtual int GetLastGameController() { return 0; }
    virtual bool IsConnected(int device);
    // SLUS has bool. The two Windows callers pass (0, 2) and (0, 0)
    // and SetStatus receives the address of the second argument.
    bool AllowPauseRumble(int device, int allow);
    ZSysInputDeviceBase* GetDevice(unsigned int type, unsigned int index);
    SMouse* GetMouseInput(unsigned int index);

    REFTAB* m_devices;
    REFTAB* m_keyboards;
    REFTAB* m_mice;
    REFTAB* m_controllers;
    REFTAB* m_other;
    float m_position[2];
    unsigned int m_controller;
    unsigned int m_gamepadFlags; // Bit zero selects the GamepadMode remapping.
    bool m_controlsEnabled;
    bool m_missingControllerDialogOpen;
};

struct IDirectInput8A;

// 49 P5 input nodes identify the gesture names and the two sets of
// orientation values. Sensitivity and the frame counter are not input nodes.
struct P5InputData
{
    int position[3];
    float delta[3];
    float yawAbs;
    float pitchAbs;
    float rollAbs;
    float yawRel;
    float pitchRel;
    float rollRel;
    int pressed[5];
    bool bent[5];
    unsigned char sensitivity[5];
    unsigned char buttons[4];
    bool clutch;
    bool leanLeft;
    bool leanRight;
    bool leanLeftShoot;
    bool leanRightShoot;
    bool menuUp;
    bool menuDown;
    bool menuLeft;
    bool menuRight;
    int frame;
    bool zoomIn;
    bool zoomOut;
    bool menuMode;
    bool yawLeft;
    bool yawRight;
    bool pitchUp;
    bool pitchDown;
    bool action[2];
    bool exclusiveClick[5];
};

// SetP5Option and InitP5 use the same nine floats as the active glove.
// Grouping the pending overrides and live values this way is provisional.
struct P5Settings
{
    float menuSlowLR;
    float menuSlowUD;
    float zoomSlow;
    float bendSensitivity[5];
    float acceleration;
};

class ZSysInputWinDeviceP5;

// Fields used in Windows P5 input. The device record stride is 0x3ec.
struct P5DeviceState
{
    unsigned char m_unknown_0000[0x3a4];
    float position[3];
    float orientation[3];
    unsigned char bend[5];
    unsigned char buttons[4];
    unsigned char m_unknown_03c5[0x3ec - 0x3c5];
};

class __declspec(dllimport) CP5DLL
{
public:
    CP5DLL();
    ~CP5DLL();
    unsigned int P5_Init();
    void P5_Close();
    void P5_SetMouseState(int, unsigned int);
    unsigned int m_unknown_0000;
    P5DeviceState* m_data;
};

// Provisional Windows subclass at 0x63bc38.
class ZSysInputWin : public ZSysInput
{
public:
    ZSysInputWin();
    virtual ~ZSysInputWin();
    virtual void DetectDevices();
    virtual void InitDevices();
    virtual void ActivateDevices();
    virtual void TermDevices();
    virtual void AcquireDevices();
    virtual void UnacquireDevices();
    virtual void Update();
    virtual void Shutdown();
    virtual P5InputData* GetP5Input();
    virtual bool HasP5();
    virtual void SetP5Option(const char* name, float value);
    virtual void InitP5();

private:
    friend class ZSysInterfaceWin;
    bool CreateDirectInput();
    void ReleaseDirectInput();
    void DisableSystemKeys();
    void RestoreSystemKeys();
    void UpdateMouseButtons();
    void UpdateFrameRate();

    IDirectInput8A* m_directInput;
    struct StickyKeys
    {
        unsigned int size;
        unsigned long flags;
    } m_stickyKeys;
    bool m_restoreStickyKeys;
    unsigned int m_keyRepeat;
    bool m_restoreKeyRepeat;
    bool m_loadP5;
    CP5DLL m_p5;
    bool m_hasP5;
    ZSysInputWinDeviceP5* m_glove;
    P5Settings m_p5Settings;
    bool m_recordTime;
};
#pragma pack(pop)

extern ZSysInput* g_pSysInput;
#endif
