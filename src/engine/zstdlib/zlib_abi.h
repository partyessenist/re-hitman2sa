#ifndef REH2_ZLIB_ABI_H
#define REH2_ZLIB_ABI_H

// Windows 1.1.3 interface used by iozip.cpp. Exports use stdcall, internal callbacks use fastcall.
struct z_stream_s
{
    unsigned char* next_in;
    unsigned int avail_in;
    unsigned long total_in;
    unsigned char* next_out;
    unsigned int avail_out;
    unsigned long total_out;
    char* msg;
    struct internal_state* state;
    void* (__fastcall *zalloc)(void*, unsigned int, unsigned int);
    void (__fastcall *zfree)(void*, void*);
    void* opaque;
    int data_type;
    unsigned long adler;
    unsigned long reserved;
};
typedef z_stream_s z_stream;

enum { Z_OK = 0, Z_STREAM_END = 1, Z_PARTIAL_FLUSH = 1, Z_FULL_FLUSH = 3, Z_FINISH = 4, Z_STREAM_ERROR = -2, Z_BUF_ERROR = -5, MAX_WBITS = 15 };
#define ZLIB_VERSION "1.1.3"

extern "C"
{
    unsigned long __stdcall crc32(unsigned long crc, const unsigned char* data, unsigned int length);
    int __stdcall deflateInit_(z_stream*, int, const char*, int);
    int __stdcall deflate(z_stream*, int);
    int __stdcall deflateEnd(z_stream*);
    int __stdcall inflateInit2_(z_stream*, int, const char*, int);
    int __stdcall inflate(z_stream*, int);
    int __stdcall inflateEnd(z_stream*);
}

#endif
