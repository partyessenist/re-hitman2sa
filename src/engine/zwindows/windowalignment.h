#ifndef REH2_WINDOWALIGNMENT_H
#define REH2_WINDOWALIGNMENT_H

// Provisional names for the ZWINOBJ alignment masks. With no bit
// in a nibble, the original coordinates on that axis are preserved.
struct WindowAlign
{
    enum
    {
        None = 0,
        Left = 1,
        Right = 2,
        CenterX = 4,
        HorizontalMask = 0x0f,
        Top = 0x10,
        Bottom = 0x20,
        CenterY = 0x40,
        VerticalMask = 0xf0
    };
};

#endif
