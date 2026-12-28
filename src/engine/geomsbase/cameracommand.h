#ifndef REH2_CAMERA_COMMAND_H
#define REH2_CAMERA_COMMAND_H

// Inferred commands sent to subscribers as geometry enters or leaves the draw set.
namespace CameraCommand
{
    enum
    {
        Leave = 0x400,
        Enter = 0x401
    };
}

#endif
