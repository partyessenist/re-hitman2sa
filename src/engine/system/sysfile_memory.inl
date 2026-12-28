// Shared by the base and Windows file service tables. VC6 emits
// these defaults in the inline COMDAT group.
inline bool ZSysFile::McLoadData(void*, unsigned int, unsigned int, int)
{
    return false;
}

inline int ZSysFile::McGetDataSize(unsigned int, int)
{
    return -1;
}

inline int ZSysFile::GetDisplayBlocks(unsigned __int64)
{
    return 0;
}
