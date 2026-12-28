#ifndef REH2_DOOR_STATE_H
#define REH2_DOOR_STATE_H

// Provisional values returned by DoorStatus. The packed initial state
// uses a separate encoding.
namespace DoorState
{
    enum
    {
        Open = 0,
        Closed = 1,
        Opening = 2,
        Closing = 3,
        WaitingToClose = 4
    };
}

#endif
