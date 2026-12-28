#ifndef REH2_ZSTL_STL_FUNCTION_H
#define REH2_ZSTL_STL_FUNCTION_H

namespace zstd
{
    template<class Predicate> class binder1st
    {
    public:
        binder1st(const Predicate& pred, const char& c) : op(pred), value(c) {}
        bool operator()(const char& other) const { return op(value, other); }

    protected:
        Predicate op;
        char value;
    };
}

#endif
