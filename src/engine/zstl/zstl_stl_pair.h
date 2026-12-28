#ifndef REH2_ZSTL_STL_PAIR_H
#define REH2_ZSTL_STL_PAIR_H

#pragma pack(push, 1)
namespace zstd
{
    template<class A, class B> struct pair
    {
        typedef A first_type;
        pair(const A& a, const B& b) : first(a), second(b) {}
        A first;
        B second;
    };
}
#pragma pack(pop)

#endif
