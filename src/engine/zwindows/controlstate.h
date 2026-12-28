#ifndef REH2_CONTROLSTATE_H
#define REH2_CONTROLSTATE_H

// Descriptive names for the control states and their graphics masks.
// Mask 4 selects HoverClr in PARAMSTR_ZWINGFXHANDLER. No transition to it is known.
struct ControlState
{
    enum
    {
        Normal = 1,
        Pushed = 2,
        Hover = 4,
        Focused = 8,
        Checked = 16,
        Disabled = 32,
        AlwaysVisible = 0x80,
        Text = Normal | Pushed | Hover | Focused | Disabled
    };
};

struct ControlFlag
{
    enum { Visible = 1, Disabled = 2 };
};

// Shared by the text buttons, controls and graphics handlers.
struct ControlColors
{
    unsigned int normal;
    unsigned int hover;
    unsigned int focused;
    unsigned int pushed;
    unsigned int disabled;
    unsigned int checked;
};

#endif
