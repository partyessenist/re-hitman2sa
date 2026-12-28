#ifndef REH2_ACTION_ACTIVATION_H
#define REH2_ACTION_ACTIVATION_H

// Values of iActionActivation. Use the spelling accepted by ExtractMappingActivation.
// SaveKeys writes DoubleClick for DoubleTap.
namespace ActionActivation
{
    enum
    {
        None, Hold, Tap, Release, FastTap, DoubleTap, HoldDown, ClickHold, Press
    };
}

// Inferred iOptions bits. These are independent of the activation value.
namespace ActionOption
{
    enum
    {
        DebugKey = 1,
        Group = 2,
        AllowDuringDebug = 4,
        Sequence = 8
    };
}

#endif
