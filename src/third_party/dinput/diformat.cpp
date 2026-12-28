// DirectInput 8 keyboard, extended mouse and extended joystick formats.
// Object order follows the SDK dilib2, dilib5 and dilib4 contributions.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#define DIRECTINPUT_VERSION 0x0800
#include "diformat.h"

#define GROUP8(entry, n) \
    entry(n), entry(n + 1), entry(n + 2), entry(n + 3), \
    entry(n + 4), entry(n + 5), entry(n + 6), entry(n + 7)
#define GROUP64(entry, n) \
    GROUP8(entry, n), GROUP8(entry, n + 8), GROUP8(entry, n + 16), GROUP8(entry, n + 24), \
    GROUP8(entry, n + 32), GROUP8(entry, n + 40), GROUP8(entry, n + 48), GROUP8(entry, n + 56)

static const DWORD optionalObject = 0x80000000;
static const DWORD anyAxis = DIDFT_AXIS | DIDFT_ANYINSTANCE;
static const DWORD anyButton = DIDFT_BUTTON | DIDFT_ANYINSTANCE;

// The SDK places the object arrays in the read-only code section.
#pragma data_seg(".text")
#define KEY(n) { &GUID_Key, (n), optionalObject | DIDFT_BUTTON | DIDFT_MAKEINSTANCE(n), 0 }
static DIOBJECTDATAFORMAT c_rgodfDIKeyboard[] = {
    GROUP64(KEY, 0), GROUP64(KEY, 64), GROUP64(KEY, 128), GROUP64(KEY, 192)
};
#undef KEY

#define MOUSE_BUTTON(n) { 0, DIMOFS_BUTTON0 + (n), anyButton | ((n) < 2 ? 0 : optionalObject), 0 }
static DIOBJECTDATAFORMAT c_rgodfDIMouse2[] = {
    { &GUID_XAxis, DIMOFS_X, anyAxis, 0 },
    { &GUID_YAxis, DIMOFS_Y, anyAxis, 0 },
    { &GUID_ZAxis, DIMOFS_Z, anyAxis | optionalObject, 0 },
    GROUP8(MOUSE_BUTTON, 0)
};
#undef MOUSE_BUTTON

// All four aspects refer to the position sliders in the original DIJOYSTATE2 format.
#define AXIS(guid, field, aspect) \
    { &GUID_##guid, FIELD_OFFSET(DIJOYSTATE2, field), anyAxis | optionalObject, aspect }
#define AXES(prefix, aspect) \
    AXIS(XAxis, prefix##X, aspect), AXIS(YAxis, prefix##Y, aspect), AXIS(ZAxis, prefix##Z, aspect), \
    AXIS(RxAxis, prefix##Rx, aspect), AXIS(RyAxis, prefix##Ry, aspect), AXIS(RzAxis, prefix##Rz, aspect), \
    AXIS(Slider, rglSlider[0], aspect), AXIS(Slider, rglSlider[1], aspect)
#define HAT(n) { &GUID_POV, DIJOFS_POV(n), DIDFT_POV | DIDFT_ANYINSTANCE | optionalObject, 0 }
#define JOY_BUTTON(n) { 0, DIJOFS_BUTTON(n), anyButton | optionalObject, 0 }
static DIOBJECTDATAFORMAT c_rgodfDIJoy2[] = {
    AXES(l, DIDOI_ASPECTPOSITION),
    HAT(0), HAT(1), HAT(2), HAT(3),
    GROUP64(JOY_BUTTON, 0), GROUP64(JOY_BUTTON, 64),
    AXES(lV, DIDOI_ASPECTVELOCITY),
    AXES(lA, DIDOI_ASPECTACCEL),
    AXES(lF, DIDOI_ASPECTFORCE)
};
#undef JOY_BUTTON
#undef HAT
#undef AXES
#undef AXIS
#undef GROUP64
#undef GROUP8

#pragma data_seg()

#define FORMAT(flags, size, objects) \
    { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), flags, size, \
      sizeof(objects) / sizeof(DIOBJECTDATAFORMAT), objects }

// The SDK emits a device preference list before each data format.
// Rows correspond to DIVIRTUAL_* genre numbers 1 through 41.
#define DRIVING { DI8DEVTYPE_DRIVING }
#define FLIGHT { DI8DEVTYPE_FLIGHT, DI8DEVTYPE_JOYSTICK }
#define STICK { DI8DEVTYPE_JOYSTICK }
#define PAD { DI8DEVTYPE_GAMEPAD, DI8DEVTYPE_JOYSTICK }
#define FIRST_PERSON { DI8DEVTYPE_1STPERSON }
#define SPORT { DI8DEVTYPE_JOYSTICK, DI8DEVTYPE_GAMEPAD }
#define CAD { DI8DEVTYPE_1STPERSON, DI8DEVTYPE_JOYSTICK }
#define GENRES { \
    DRIVING, DRIVING, DRIVING, FLIGHT, FLIGHT, STICK, STICK, \
    PAD, FIRST_PERSON, FIRST_PERSON, PAD, PAD, \
    PAD, PAD, PAD, PAD, PAD, PAD, PAD, PAD, PAD, PAD, PAD, PAD, PAD, PAD, PAD, \
    SPORT, SPORT, PAD, PAD, PAD, PAD, PAD, \
    CAD, CAD, CAD, CAD, { DI8DEVTYPE_GAMEPAD }, PAD, STICK }

// VC6 emits the selectany descriptors in reverse declaration order.
extern "C" {
extern __declspec(selectany) const DIFormatStorage DIJoystick2 =
    { GENRES, FORMAT(DIDF_ABSAXIS, sizeof(DIJOYSTATE2), c_rgodfDIJoy2) };
extern __declspec(selectany) const DIFormatStorage DIMouse2 =
    { GENRES, FORMAT(DIDF_RELAXIS, sizeof(DIMOUSESTATE2), c_rgodfDIMouse2) };
extern __declspec(selectany) const DIFormatStorage DIKeyboard =
    { GENRES, FORMAT(DIDF_RELAXIS, 256, c_rgodfDIKeyboard) };
}
