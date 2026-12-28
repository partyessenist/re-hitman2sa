#ifndef REH2_MD5_H
#define REH2_MD5_H

struct MD5_t
{
    MD5_t() { reset(); }
    void reset();
    unsigned char bytes[16];
};

class MD5Engine_t
{
public:
    void reset();
    void update(unsigned char* input, unsigned int length);
    void final(MD5_t& digest);

private:
    void transform(unsigned char* block);
    void encode(unsigned char* output, unsigned int* input, unsigned int length);
    void decode(unsigned int* output, unsigned char* input, unsigned int length);

    unsigned int state[4];
    unsigned int count[2];
    unsigned char buffer[64];
};

#endif
