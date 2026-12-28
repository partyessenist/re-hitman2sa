#ifndef REH2_SYNTH_STREAM_H
#define REH2_SYNTH_STREAM_H

#include <stdio.h>

#pragma pack(push, 1)
class CSynthStreamManager;
class ZSoundStream
{
public:
    enum { BlockCount = 2, ADPCMBlockBytes = 8192, VorbisBlockBytes = 32768, PCMBlockBytes = 65536 };
    enum { LastBlock = 1, LoadedBlock = 2 };
    enum { Waiting = 0, Data = 1, LastData = 2, Ended = 3 };

    ZSoundStream();
    virtual ~ZSoundStream();
    virtual void Reset();
    virtual void Read(int count);
    virtual bool BeginRead();
    bool Ready();
    bool Update();
    int GetData(void*, int, int*, char**);

    char* BlockPointer(int block) const { return m_data + m_blockSize * block; }
    char* ReadPointer(int block) const { return BlockPointer(block) + m_readOffset; }

    unsigned int m_unknown_0004;
    int m_readSize;
    int m_writeOffset;
    bool m_completed;
    bool m_pending;
    int m_loaded[BlockCount];
    int m_flags[BlockCount];
    int m_readBlock;
    bool m_ended;
    int m_start;
    int m_blockCount;
    int m_writeBlock;
    int m_size;
    int m_position;
    int m_blockSize;
    CSynthStreamManager* m_manager;
    char* m_data;
    bool m_looping;
    bool m_inUse;
    bool m_ready;
    bool m_retry;
    int m_lastSize;
    int m_pendingCount;
    int m_readOffset;
    int m_loopOffset;
};

class CSynthStreamManager
{
public:
    enum { MaxStreams = 4 };

    CSynthStreamManager();
    virtual void Initialize();
    virtual ZSoundStream* Open(char*, unsigned int, unsigned int, unsigned int);
    virtual void Update();
    virtual int Request(ZSoundStream*, int offset, int size, int block) = 0;
    virtual void Restore(const char*);
    virtual void Clear();

    int m_unknown_0004;
    int m_current;
    int m_unknown_000c;
    ZSoundStream m_streams[MaxStreams];
    bool m_enabled;
    int m_streamCount;
    bool m_retry;
    char m_path[256];
};

class CWindowsSynthStreamManager : public CSynthStreamManager
{
public:
    virtual void Initialize();
    virtual void Update();
    virtual int Request(ZSoundStream*, int offset, int size, int block);
    virtual void Restore(const char*);
    virtual void Close();
    bool StartThread();
    bool Busy();

    void* m_thread;
    void* m_requestEvent;
    void* m_closeEvent;
    FILE* m_file;
    int m_fileOffset;
    char* m_target;
    int m_offset;
    int m_size;
    int m_block;
};
#pragma pack(pop)

#endif
