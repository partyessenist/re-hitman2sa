#ifndef REH2_SERIALIZE_H
#define REH2_SERIALIZE_H

#include "engine/system/debugbreak.h"
#include "engine/target.h"
#include "engine/zstl/string"

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();

#pragma pack(push, 1)
class SerialInfo_t
{
public:
    SerialInfo_t() : bulk(0), current(0), end(0), external(false) {}
    virtual ~SerialInfo_t();
    virtual char* getCurrentOffset() { return current; }
    virtual void addToOffset(int size) { current += size; }
    virtual void allocBulk(int size);
    virtual char* getBulk() { return bulk; }

    virtual void setBulk(char* data, int size)
    {
        current = bulk = data;
        end = data + size;
        bulkSize = size;
        external = true;
    }

#ifdef REH2_FULL_NIF
    void finishWriting()
    {
        bulkSize = current - bulk;
        end = current;
    }
#endif
    virtual int getBulkSize() { return bulkSize; }
    virtual int size() { return current - bulk; }
    virtual int remaining() { return end - current; }

    virtual void saveuint16(unsigned short value) { write(value); }
    virtual void saveint16(short value) { write(value); }
    virtual void saveuint32(unsigned int value) { write(value); }
    virtual void saveint32(int value) { write(value); }
    virtual void savebool(bool value)
    {
        check(sizeof(int));
        int word = value;
        memcpy(current, &word, sizeof(word));
        current += sizeof(word);
    }
    virtual void savefloat(float value) { write(value); }
    virtual void savestring(const zstd::string& value) { writeString(value); }
    virtual void saveistring(const istring& value) { writeString(value); }

    virtual void savecharptr(const char* value)
    {
        int bytes = strlen(value) + 1;
        check(bytes);
        strcpy(current, value);
        current += bytes;
    }

    virtual void savevoiddata(const char* data, int size)
    {
        check(size);
        if (data)
            memcpy(current, data, size);
        else
            memset(current, 0, size);
        current += size;
    }

    virtual void loadbool(bool& value)
    {
        int word;
        read(word);
        value = word != 0;
    }

    virtual void loadcharptr(const char*& value)
    {
        value = current;
        while (*current)
            ++current;
        ++current;
    }

    virtual void loaduint16(unsigned short& value) { read(value); }
    virtual void loadint16(short& value) { read(value); }
    virtual void loaduint32(unsigned int& value) { read(value); }
    virtual void loadint32(int& value) { read(value); }

    virtual void loadfloat(float& value)
    {
        float temp;
        check(sizeof(temp));
        memcpy(&temp, current, sizeof(temp));
        value = temp;
        current += sizeof(temp);
    }

    virtual void loadstring(zstd::string& value) { readString(value); }
    virtual void loadistring(istring& value) { readString(value); }

    virtual void loadvoiddata(char* data, int size)
    {
        check(size);
        memcpy(data, current, size);
        current += size;
    }

    virtual void rewind(unsigned int offset) { current = bulk + offset; }

protected:
    void setStreamSize(int size)
    {
        bulk = 0;
        bulkSize = size;
        current = end = 0;
    }

private:
    void check(int bytes)
    {
        if (current + bytes > end)
        {
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
        }
    }

    template<class T> void write(const T& value)
    {
        check(sizeof(T));
        memcpy(current, &value, sizeof(T));
        current += sizeof(T);
    }

    template<class T> void read(T& value)
    {
        check(sizeof(T));
        memcpy(&value, current, sizeof(T));
        current += sizeof(T);
    }

    template<class T> void writeString(const T& value)
    {
        int bytes = value.size() + 1;
        check(bytes);
        strcpy(current, value.c_str());
        current += bytes;
    }

    template<class T> void readString(T& value)
    {
        value = current;
        current += value.size() + 1;
        check(0);
    }

protected:
    char* bulk;
    char* current;
    char* end;
    int bulkSize;
    bool external;
};
#pragma pack(pop)

#endif
