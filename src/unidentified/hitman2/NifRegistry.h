#ifndef REH2_NIFREGISTRY_H
#define REH2_NIFREGISTRY_H

struct HKEY__;

// Provisional Windows registry wrapper. DumpNifLib is the only known caller.
#pragma pack(push, 1)
class NifRegistry
{
public:
    explicit NifRegistry(bool create);
    virtual ~NifRegistry();
    bool Open(const char* name);
    bool GetString(const char* name, char* result);

private:
    long OpenKey(const char* path);

    bool m_create;
    HKEY__* m_key;
};
#pragma pack(pop)

#endif
