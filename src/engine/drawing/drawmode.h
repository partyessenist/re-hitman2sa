#ifndef REH2_DRAWMODE_H
#define REH2_DRAWMODE_H

// Names are provisional. Earlier PlotStatCounters reports "sub", "mul",
// "opac", "hardopac" and "shadow" for five distinct lDrawMode bits.
// SLUS AddDrawModeRegs also tests the clamp, depth and additive bits.
namespace DrawMode
{
    enum
    {
        Blend = 1,
        Additive = 0x2,
        Subtractive = 0x4,
        Multiply = 0x8,
        Textured = 0x10,
        StaticLight = 0x40,
        ReceiveLight = 0x80,
        BumpMap = 0x100,
        Opacity = 0x200,
        HardOpacity = 0x400,
        Mirror = 0x800,
        EnvironmentMap = 0x1000,
        Shadow = 0x2000,
        ClampU = 0x4000,
        ClampV = 0x8000,
        DepthAlways = 0x20000,
        NoDepthWrite = 0x40000,
        TwoSided = 0x80000,
        NoFog = 0x100000,
        NoDepthSort = 0x200000,
        UseAlpha = 0x400000,
        SkipStrip = 0x800000,
        FlatDirectional = 0x1000000,
        Window = Textured | DepthAlways | NoDepthWrite,
        // Windows rendering masks. SLUS uses 0x400607 for blending.
        DepthSortMask = Blend | Opacity,
        BlendMask = Blend | Additive | Subtractive | Opacity | HardOpacity | Shadow | UseAlpha
    };
}

#endif
