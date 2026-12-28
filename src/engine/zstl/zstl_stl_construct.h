#ifndef REH2_ZSTL_CONSTRUCT_H
#define REH2_ZSTL_CONSTRUCT_H

// Include <new> in units that instantiate construct. Pulling it into every
// map consumer changes the exception specification of delete under VC6
// and suppresses the image destructor's unwind actions.

// The EE specialization names put the false tag at global scope.
struct __false_type {};

namespace zstd
{
    template<class T> inline void __fastcall construct(T* place, const T& value)
    {
        new (place) T(value);
    }

    template<class Value> inline void __fastcall _Destroy(Value* obj)
    {
        obj->~Value();
    }

    // For PState the VC6 inlining limit exposes both the single-object
    // and range destroy layers. Keep the existing shorter path for TUs
    // using a smaller inline depth, including the script interfaces.
#ifdef REH2_ZSTL_LAYERED_DESTROY
    template<class T> void __fastcall destroy(T* value)
    {
        _Destroy(value);
    }

    template<class Iterator> void __fastcall __destroy_aux(Iterator first, Iterator last, __false_type)
#else
    template<class Iterator> void __destroy_aux(Iterator first, Iterator last, __false_type)
#endif
    {
        for (; first != last; ++first)
#ifdef REH2_ZSTL_LAYERED_DESTROY
            destroy(first);
#else
            _Destroy(first);
#endif
    }

    template<class Iterator, class Value> void __destroy(Iterator first, Iterator last, Value*)
    {
        __destroy_aux(first, last, __false_type());
    }

#ifdef REH2_ZSTL_LAYERED_DESTROY
    template<class T> void __fastcall _Destroy(T* first, T* last)
    {
        __destroy(first, last, (T*)0);
    }
#endif

    template<class T> void destroy(T* first, T* last)
    {
#ifdef REH2_ZSTL_LAYERED_DESTROY
        _Destroy(first, last);
#else
        __destroy(first, last, (T*)0);
#endif
    }
}

#endif
