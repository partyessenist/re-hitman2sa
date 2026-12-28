#ifndef REH2_EVENTTYPE_H
#define REH2_EVENTTYPE_H

// Inferred names from the dispatch slots in ZBaseConRout::DoEvent.
namespace EventType
{
    enum
    {
        Init = 1,
        Init2 = 2,
        End = 4,
        TimeUpdate = 8,
        FrameUpdate = 0x10,
        Command = 0x20,
        PushPopScene = 0x40
    };
}

#endif
