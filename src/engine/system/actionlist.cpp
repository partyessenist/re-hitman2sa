#include "engine/system/actions.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

// SLUS groups the shared tables in actionlist.cpp. The input names
// and display strings here are for Windows. Each list length includes
// its final empty node. Order controls the offsets assigned at startup.
SInput MouseInputList[] =
{
    { "M_LBUTTON", 0, "Mouse left button" },
    { "M_RBUTTON", 1, "Mouse right button" },
    { "M_MBUTTON", 2, "Mouse middle button" },
    { "M_BUTTON4", 3, "Mouse button 4" },
    { "M_BUTTON5", 4, "Mouse button 5" },
    { "M_WHEEL_UP", 5, "Mouse wheel up" },
    { "M_WHEEL_DOWN", 6, "Mouse wheel down" },
    { "M_UP", 7, "Mouse up" },
    { "M_DOWN", 8, "Mouse down" },
    { "M_RIGHT", 9, "Mouse right" },
    { "M_LEFT", 10, "Mouse left" },
    { 0, 0, 0 }
};

// Windows reuses the same GC_ names for all four controllers.
// Face button labels are UTF-8 private-use glyphs in the game font.
#define CONTROLLER_INPUTS(triangle, circle, cross, square, selectName, startName) \
    { "GC_AXIS1_UP", 0, "left analog up" }, \
    { "GC_AXIS1_DOWN", 1, "left analog down" }, \
    { "GC_AXIS1_LEFT", 2, "left analog left" }, \
    { "GC_AXIS1_RIGHT", 3, "left analog right" }, \
    { "GC_AXIS2_UP", 4, "right analog up" }, \
    { "GC_AXIS2_DOWN", 5, "right analog down" }, \
    { "GC_AXIS2_LEFT", 6, "right analog left" }, \
    { "GC_AXIS2_RIGHT", 7, "right analog right" }, \
    { "GC_TRIANGLE", 8, triangle }, \
    { "GC_CIRCLE", 9, circle }, \
    { "GC_CROSS", 10, cross }, \
    { "GC_SQUARE", 11, square }, \
    { "GC_LEFT2", 12, "L2" }, \
    { "GC_RIGHT2", 13, "R2" }, \
    { "GC_LEFT1", 14, "L1" }, \
    { "GC_RIGHT1", 15, "R1" }, \
    { "GC_SELECT", 16, selectName }, \
    { "GC_ABUTLEFT", 17, "L3" }, \
    { "GC_ABUTRIGHT", 18, "R3" }, \
    { "GC_START", 19, startName }, \
    { "GC_UP", 20, "up" }, \
    { "GC_RIGHT", 21, "right" }, \
    { "GC_DOWN", 22, "down" }, \
    { "GC_LEFT", 23, "left" }, \
    { 0, 0, 0 }

SInput GameControllerInputList[] =
{
    CONTROLLER_INPUTS("\xee\x80\x86", "\xee\x80\x84", "\xee\x80\x87", "\xee\x80\x85", "SelectButton", "start")
};

SInput GameControllerInputList2[] =
{
    CONTROLLER_INPUTS("\xee\x80\x83", "\xee\x80\x80", "\xee\x80\x82", "\xee\x80\x81", "SelectButton", "start")
};

SInput GameControllerInputList3[] =
{
    CONTROLLER_INPUTS("\xee\x80\x83", "\xee\x80\x80", "\xee\x80\x82", "\xee\x80\x81", "select", "SelectButton")
};

SInput GameControllerInputList4[] =
{
    CONTROLLER_INPUTS("\xee\x80\x83", "\xee\x80\x80", "\xee\x80\x82", "\xee\x80\x81", "SelectButton", "start")
};

#undef CONTROLLER_INPUTS

SInput KeysInputList[] =
{
    { "K_ESCAPE", DIK_ESCAPE, "Escape" },
    { "K_1", DIK_1, "1" },
    { "K_2", DIK_2, "2" },
    { "K_3", DIK_3, "3" },
    { "K_4", DIK_4, "4" },
    { "K_5", DIK_5, "5" },
    { "K_6", DIK_6, "6" },
    { "K_7", DIK_7, "7" },
    { "K_8", DIK_8, "8" },
    { "K_9", DIK_9, "9" },
    { "K_0", DIK_0, "0" },
    { "K_MINUS", DIK_MINUS, "-" },
    { "K_EQUAL", DIK_EQUALS, "=" },
    { "K_BACK", DIK_BACK, "Backspace" },
    { "K_TAB", DIK_TAB, "Tab" },
    { "K_Q", DIK_Q, "Q" },
    { "K_W", DIK_W, "W" },
    { "K_E", DIK_E, "E" },
    { "K_R", DIK_R, "R" },
    { "K_T", DIK_T, "T" },
    { "K_Y", DIK_Y, "Y" },
    { "K_U", DIK_U, "U" },
    { "K_I", DIK_I, "I" },
    { "K_O", DIK_O, "O" },
    { "K_P", DIK_P, "P" },
    { "K_AA", DIK_LBRACKET, "Danish AA" },
    { "???", 0x1b, "???" },
    { "K_RETURN", DIK_RETURN, "Return" },
    { "K_LCONTROL", DIK_LCONTROL, "Control" },
    { "K_A", DIK_A, "A" },
    { "K_S", DIK_S, "S" },
    { "K_D", DIK_D, "D" },
    { "K_F", DIK_F, "F" },
    { "K_G", DIK_G, "G" },
    { "K_H", DIK_H, "H" },
    { "K_J", DIK_J, "J" },
    { "K_K", DIK_K, "K" },
    { "K_L", DIK_L, "L" },
    { "K_AE", DIK_SEMICOLON, "Danish AE" },
    { "K_OE", DIK_APOSTROPHE, "Danish OE" },
    { "???", 0x29, "???" },
    { "K_LSHIFT", DIK_LSHIFT, "Left Shift" },
    { "K_APOSTROPH", DIK_BACKSLASH, "'" },
    { "K_Z", DIK_Z, "Z" },
    { "K_X", DIK_X, "X" },
    { "K_C", DIK_C, "C" },
    { "K_V", DIK_V, "V" },
    { "K_B", DIK_B, "B" },
    { "K_N", DIK_N, "N" },
    { "K_M", DIK_M, "M" },
    { "K_COMMA", DIK_COMMA, "," },
    { "K_PERIOD", DIK_PERIOD, "." },
    { "K_DIVIDE", DIK_SLASH, "" },
    { "K_RSHIFT", DIK_RSHIFT, "Right shift" },
    { "K_MULTIPLY", DIK_MULTIPLY, "Num *" },
    { "K_LALT", DIK_LMENU, "Left Alt" },
    { "K_SPACE", DIK_SPACE, "Space" },
    { "K_CAPITAL", DIK_CAPITAL, "" },
    { "K_F1", DIK_F1, "F1" },
    { "K_F2", DIK_F2, "F2" },
    { "K_F3", DIK_F3, "F3" },
    { "K_F4", DIK_F4, "F4" },
    { "K_F5", DIK_F5, "F5" },
    { "K_F6", DIK_F6, "F6" },
    { "K_F7", DIK_F7, "F7" },
    { "K_F8", DIK_F8, "F8" },
    { "K_F9", DIK_F9, "F9" },
    { "K_F10", DIK_F10, "F10" },
    { "K_NUMLOCK", DIK_NUMLOCK, "Num lock" },
    { "K_SCROLL", DIK_SCROLL, "Scroll" },
    { "K_NUMPAD7", DIK_NUMPAD7, "Num 7" },
    { "K_NUMPAD8", DIK_NUMPAD8, "Num 8" },
    { "K_NUMPAD9", DIK_NUMPAD9, "Num 9" },
    { "K_SUBTRACT", DIK_SUBTRACT, "Num -" },
    { "K_NUMPAD4", DIK_NUMPAD4, "Num 4" },
    { "K_NUMPAD5", DIK_NUMPAD5, "Num 5" },
    { "K_NUMPAD6", DIK_NUMPAD6, "Num 6" },
    { "K_ADD", DIK_ADD, "Num +" },
    { "K_NUMPAD1", DIK_NUMPAD1, "Num 1" },
    { "K_NUMPAD2", DIK_NUMPAD2, "Num 2" },
    { "K_NUMPAD3", DIK_NUMPAD3, "Num 3" },
    { "K_NUMPAD0", DIK_NUMPAD0, "Num 0" },
    { "K_DECIMAL", DIK_DECIMAL, "Num ," },
    { "K_SNAPSHOT", 0x54, "" },
    { "???", 0x55, "???" },
    { "K_LESS", DIK_OEM_102, "<" },
    { "K_F11", DIK_F11, "F11" },
    { "K_F12", DIK_F12, "F12" },
    { "???", 0x59, "???" },
    { "???", 0x5a, "???" },
    { "???", 0x5b, "???" },
    { "???", 0x5c, "???" },
    { "???", 0x5d, "???" },
    { "???", 0x5f, "???" },
    { "???", 0x60, "???" },
    { "???", 0x61, "???" },
    { "???", 0x62, "???" },
    { "K_HELP", 0x63, "" },
    { "K_F13", DIK_F13, "F13" },
    { "K_F14", DIK_F14, "F14" },
    { "K_F15", DIK_F15, "F15" },
    { "K_F16", 0x67, "F16" },
    { "K_F17", 0x68, "F17" },
    { "K_F18", 0x69, "F18" },
    { "K_F19", 0x6a, "F19" },
    { "K_F20", 0x6b, "F20" },
    { "K_F21", 0x6c, "F21" },
    { "K_F22", 0x6d, "F22" },
    { "K_F23", 0x6e, "F23" },
    { "???", 0x6f, "???" },
    { "???", 0x70, "???" },
    { "???", 0x71, "???" },
    { "???", 0x72, "???" },
    { "???", 0x73, "???" },
    { "???", 0x74, "???" },
    { "???", 0x75, "???" },
    { "K_F24", 0x76, "F24" },
    { "???", 0x77, "???" },
    { "???", 0x78, "???" },
    { "???", 0x79, "???" },
    { "???", 0x7a, "???" },
    { "???", 0x7b, "???" },
    { "???", 0x7c, "???" },
    { "???", 0x7d, "???" },
    { "???", 0x7e, "???" },
    { "???", 0x7f, "???" },
    { "???", 0x80, "???" },
    { "K_NUMRETURN", DIK_NUMPADENTER, "Num return" },
    { "K_RCONTROL", DIK_RCONTROL, "Right ctrl" },
    { "K_NUMDEL", DIK_NUMPADCOMMA, "Numpad del or comma" },
    { "K_NUMDIVIDE", DIK_DIVIDE, "Num /" },
    { "K_RALT", DIK_RMENU, "Right Alt" },
    { "K_PAUSE", DIK_PAUSE, "Pause" },
    { "K_HOME", DIK_HOME, "Home" },
    { "K_UP", DIK_UP, "Up" },
    { "K_PRIOR", DIK_PRIOR, "Pg up" },
    { "K_LEFT", DIK_LEFT, "Left" },
    { "K_RIGHT", DIK_RIGHT, "Right" },
    { "K_END", DIK_END, "End" },
    { "K_DOWN", DIK_DOWN, "Down" },
    { "K_INSERT", DIK_INSERT, "Insert" },
    { "K_NEXT", DIK_NEXT, "Pg down" },
    { "K_DELETE", DIK_DELETE, "Delete" },
    { "K_RMENU", DIK_RWIN, "" },
    { "K_CANCEL", 0x146, "" },
    { "K_CLEAR", 0x14c, "" },
    { "K_SELECT", 0xfc, "" },
    { 0, 0, 0 }
};

SInput g_p5Inputs[] =
{
    { "P5_X", 0, "Dataglove X" },
    { "P5_Y", 1, "Dataglove Y" },
    { "P5_Z", 2, "Dataglove Z" },
    { "P5_X_MICKEY", 3, "Dataglove X Mickey" },
    { "P5_Y_MICKEY", 4, "Dataglove Y Mickey" },
    { "P5_Z_MICKEY", 5, "Dataglove Z Mickey" },
    { "P5_YAW_ABS", 6, "Dataglove Yaw Absolute" },
    { "P5_PITCH_ABS", 7, "Dataglove Pitch Absolute" },
    { "P5_ROLL_ABS", 8, "Dataglove Roll Absolute" },
    { "P5_YAW_REL", 9, "Dataglove Yaw Relative" },
    { "P5_PITCH_REL", 10, "Dataglove Pitch Relative" },
    { "P5_ROLL_REL", 11, "Dataglove Roll Relative" },
    { "P5_CLICKEDGE0", 12, "Dataglove Thumb Edge" },
    { "P5_CLICKEDGE1", 13, "Dataglove Index Edge" },
    { "P5_CLICKEDGE2", 14, "Dataglove Middle Edge" },
    { "P5_CLICKEDGE3", 15, "Dataglove Ring Edge" },
    { "P5_CLICKEDGE4", 16, "Dataglove Pinky Edge" },
    { "P5_CLICKLEVEL0", 17, "Dataglove Thumb Level" },
    { "P5_CLICKLEVEL1", 18, "Dataglove Index Level" },
    { "P5_CLICKLEVEL2", 19, "Dataglove Middle Level" },
    { "P5_CLICKLEVEL3", 20, "Dataglove Ring Level" },
    { "P5_CLICKLEVEL4", 21, "Dataglove Pinky Level" },
    { "P5_BUTTON0", 22, "Dataglove Button A" },
    { "P5_BUTTON1", 23, "Dataglove Button B" },
    { "P5_BUTTON2", 24, "Dataglove Button C" },
    { "P5_BUTTON3", 25, "Dataglove Button D" },
    { "P5_CLUTCH", 26, "Dataglove Pinky Level" },
    { "P5_LEAN_LEFT", 27, "Dataglove Lean Left" },
    { "P5_LEAN_RIGHT", 28, "Dataglove Lean Right" },
    { "P5_LEAN_LEFT_SHOOT", 29, "Dataglove Lean Left Shoot" },
    { "P5_LEAN_RIGHT_SHOOT", 30, "Dataglove Lean Right Shoot" },
    { "P5_UP", 31, "Dataglove Up" },
    { "P5_DOWN", 32, "Dataglove Down" },
    { "P5_LEFT", 33, "Dataglove Left" },
    { "P5_RIGHT", 34, "Dataglove Right" },
    { "P5_ZOOMIN", 35, "Dataglove Zoom IN" },
    { "P5_ZOOMOUT", 36, "Dataglove Zoom OUT" },
    { "P5_MENUMODE", 37, "Dataglove Menu Mode" },
    { "P5_YAW_LEFT", 38, "Dataglove Yaw Left" },
    { "P5_YAW_RIGHT", 39, "Dataglove Yaw Right" },
    { "P5_PITCH_UP", 40, "Dataglove Pitch Up" },
    { "P5_PITCH_DOWN", 41, "Dataglove Pitch Down" },
    { "P5_ACTION0", 42, "Dataglove Action 0" },
    { "P5_ACTION1", 43, "Dataglove Action 1" },
    { "P5_EXCL_CLICK0", 44, "Dataglove Exclusive Click 0" },
    { "P5_EXCL_CLICK1", 45, "Dataglove Exclusive Click 1" },
    { "P5_EXCL_CLICK2", 46, "Dataglove Exclusive Click 2" },
    { "P5_EXCL_CLICK3", 47, "Dataglove Exclusive Click 3" },
    { "P5_EXCL_CLICK4", 48, "Dataglove Exclusive Click 4" },
    { 0, 0, 0 }
};

SInputList InputLists[] =
{
    { 0, "KeysInputList", KeysInputList, sizeof(KeysInputList) / sizeof(SInput) },
    { 0, "MouseInputList", MouseInputList, sizeof(MouseInputList) / sizeof(SInput) },
    { 0, "GameControllerInputList", GameControllerInputList, sizeof(GameControllerInputList) / sizeof(SInput) },
    { 0, "GameControllerInputList2", GameControllerInputList2, sizeof(GameControllerInputList2) / sizeof(SInput) },
    { 0, "GameControllerInputList3", GameControllerInputList3, sizeof(GameControllerInputList3) / sizeof(SInput) },
    { 0, "GameControllerInputList4", GameControllerInputList4, sizeof(GameControllerInputList4) / sizeof(SInput) },
    { 0, "P5InputList", g_p5Inputs, sizeof(g_p5Inputs) / sizeof(SInput) },
    { 0, 0, 0, 0 }
};

// The shared scan table maps both 0x150 and 0x151 to DIK_DOWN.
SInputConvertionList InputConvertionList[] =
{
    { 0x11c, DIK_NUMPADENTER },
    { 0x11d, DIK_RCONTROL },
    { 0x135, DIK_DIVIDE },
    { 0x138, DIK_RWIN },
    { 0x148, DIK_UP },
    { 0x14b, DIK_LEFT },
    { 0x14d, DIK_RIGHT },
    { 0x150, DIK_DOWN },
    { 0x146, 0x146 },
    { 0x147, DIK_HOME },
    { 0x149, DIK_PRIOR },
    { 0x14c, 0x14c },
    { 0x14f, DIK_END },
    { 0x151, DIK_DOWN },
    { 0x152, DIK_INSERT },
    { 0x153, DIK_DELETE },
    { 0, 0 }
};

// The same two records follow the scan table on SLUS. The symbol name
// survives there. The shared pair type and the Windows name are inferred.
SInputConvertionList PS2GamePadConvertion[] =
{
    { 0, 1 },
    { 0, 0 }
};
