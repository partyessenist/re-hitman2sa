#ifndef REH2_DIRECTINPUT_FORMAT_H
#define REH2_DIRECTINPUT_FORMAT_H

#include <dinput.h>

// Each SDK data format follows its own copy of DiGenreDeviceOrder.
// Model that contribution as a unit so VC6 retains the descriptor offset.
struct DIFormatStorage
{
    BYTE deviceOrder[41][12];
    DIDATAFORMAT format;
};

extern "C" {
extern const DIFormatStorage DIKeyboard;
extern const DIFormatStorage DIMouse2;
extern const DIFormatStorage DIJoystick2;
}

#endif
