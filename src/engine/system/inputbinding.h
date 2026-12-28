#ifndef REH2_INPUT_BINDING_H
#define REH2_INPUT_BINDING_H

// Inferred tags in the high word of an input binding. A raw node
// already indexes the combined lists and needs no device translation.
namespace InputBinding
{
    enum Device
    {
        Keyboard = 0,
        Mouse = 1,
        GameController = 2,
        RawNode = 0x42
    };
}

static inline unsigned int BindingDevice(unsigned int code)
{
    return code >> 16;
}

static inline unsigned int BindingIndex(unsigned int code)
{
    return code & 0xffff;
}

static inline int BindRawNode(int node)
{
    return node | (InputBinding::RawNode << 16);
}

#endif
