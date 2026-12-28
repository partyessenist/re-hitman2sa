#ifndef REH2_BASEPRIM_H
#define REH2_BASEPRIM_H

// Provisional slot names from callers and D3D primitive shapes.
// These are indices in the base primitive table, not primitive handles.
namespace BasePrim
{
    enum
    {
        Box = 0,
        // Bright XZ and Y use bits 0 and 1 of the active axis.
        // Slots 5 through 8 repeat the first four handles.
        FirstAxis = 1,
        Sphere = 9,
        Grid = 10,
        Cone = 11,
        Arc = 12,
        Pyramid = 13,
        CylinderOutline = 14,
        Spot = 15,
        SpotSelected = 16,
        SpotFallOffCone = 17,
        SpotFallOffCap = 18,
        SpotHotSpotCone = 19,
        SpotHotSpotCap = 20,
        DirectHotSpot = 21,
        DirectFallOff = 22,
        Omni = 23,
        OmniSelected = 24,
        OmniFallOff = 25,
        OmniHotSpot = 26,
        CameraFov = 27,
        Camera = 28,
        CameraSelected = 29,
        SoundFallOffCone = 30,
        SoundFallOffCap = 31,
        SoundHotSpotCone = 32,
        SoundHotSpotCap = 33,
        SelectGeom = 34,
        SelectGroup = 35,
        Triangle = 36,
        FilledSquare = 37,
        Square = 38,
        ArrowOutline = 39,
        Sound = 40,
        SoundSelected = 41,
        BoxPrimitive = 42,
        CubeGridLine = 43,
        DiagonalLine = 44,
        PlayerLine = 45,
        UnitAxes = 46,
        Tetrahedron = 47,
        BrightTetrahedron = 48,
        SphericalGrid = 49,
        SquareSpotHotSpot = 50,
        SquareSpotFallOff = 51,
        UnlinkedGateTriangle = 52
    };
}

#endif
