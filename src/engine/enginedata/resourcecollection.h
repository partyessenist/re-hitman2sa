#ifndef REH2_RESOURCECOLLECTION_H
#define REH2_RESOURCECOLLECTION_H

class Resource
{
public:
    void SetKey(const char* key);
    void SetData(char* data);
    const char* GetText();
    const char* GetFilename();
    const char* GetMetaInfo();

private:
    char* m_data;
    char m_key[256];
    char m_filename[256];
};

class ResourceCollection
{
public:
    ResourceCollection();
    ~ResourceCollection();
    void SetBuffer(char* buffer);
    void LoadFile(char* path);
    bool HasResource(const char* key);
    Resource* GetResource(const char* key, Resource* result);

    // The two overloads appear in reverse order in the Windows table.
    virtual const char* GetResourceText(const char* id);
    virtual const char* GetResourceText(const char* group, const char* id);

private:
    void ReleaseBuffer();
    char* Lookup(const char* key, const char* buffer);
    char* m_buffer;
};

#endif
