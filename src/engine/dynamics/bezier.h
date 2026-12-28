#ifndef REH2_BEZIER_H
#define REH2_BEZIER_H

#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

// PS2 bezier.h supplies the template and signatures. Only the float
// specialization and its four three-component points are established.
template<class T>
class Spline
{
public:
    Spline() : length(-1.0f) {}

    void Define(T* first, T* second, T* third, T* last)
    {
        vcpy(p0, first);
        vcpy(p1, second);
        vcpy(p2, third);
        vcpy(p3, last);
    }

    // Keep the four contributions in each GetPoint body. A separate
    // helper changes which calls VC6 inlines in GetClosestPoint.
#define REH2_CUBIC_POINT(pos, tmp, t, tt, s, ss) \
    do { \
        T sss = ss * s; \
        T ttt = tt * t; \
        vscalar(tmp, p0, sss); \
        vadd(pos, tmp); \
        vscalar(tmp, p1, ss * t * 3.0f); \
        vadd(pos, tmp); \
        vscalar(tmp, p2, s * tt * 3.0f); \
        vadd(pos, tmp); \
        vscalar(tmp, p3, ttt); \
        vadd(pos, tmp); \
    } while (0)

    void GetPoint(T* pos, T t)
    {
        vset(pos, 0.0f, 0.0f, 0.0f);
        T tt = t * t;
        T s = 1.0f - t;
        T ss = s * s;
        T tmp[3];
        REH2_CUBIC_POINT(pos, tmp, t, tt, s, ss);
    }

    void GetPoint(T* pos, T* velocity, T t)
    {
        T tmp[3];
        vset(pos, 0.0f, 0.0f, 0.0f);
        // A near-zero tangent retries at a nearby time. Keep the
        // position at the requested time even when the tangent changes.
        T speed2;
        bool first = true;
        do
        {
            T tt = t * t;
            T s = 1.0f - t;
            T ss = s * s;
            if (first)
            {
                first = false;
                REH2_CUBIC_POINT(pos, tmp, t, tt, s, ss);
            }
            vsub(tmp, p1, p0);
            const T degree = 3.0f;
            T k0 = ss * degree;
            vscalar(velocity, tmp, k0);
            vsub(tmp, p2, p1);
            T st = s * t;
            T k1 = st * (2.0f * degree);
            vaddscalar(velocity, tmp, k1);
            vsub(tmp, p3, p2);
            T k2 = tt * degree;
            vaddscalar(velocity, tmp, k2);
            if (t < 0.5f)
                t += 0.1f;
            else
                t -= 0.1f;
            speed2 = vlen2(velocity);
        } while (speed2 < 1.0f / 8192.0f);
    }

#undef REH2_CUBIC_POINT

    T GetClosestPoint(const T* point, T& t, T* pos, int iterations)
    {
        T start = 0.0f;
        T end = 1.0f;
        for (int i = 0; i < iterations; ++i)
        {
            T mid = (start + end) * 0.5f;
            T a[3], b[3];
            GetPoint(a, start);
            GetPoint(b, end);
            T da = vdist2(a, point);
            T db = vdist2(b, point);
            if (da < db)
                end = mid;
            else
                start = mid;
        }
        t = (start + end) * 0.5f;
        GetPoint(pos, t);
        return vdist(pos, point);
    }

    T GetSplineLen()
    {
        if (length != -1.0f)
            return length;
        length = GetLen(0.0f, 1.0f);
        return length;
    }

    T GetLen(T start, T end)
    {
        return GetLen2(start, end, 0);
    }

    T GetLen2(T start, T end, int depth)
    {
        T a[3], b[3], mid[3], delta[3];
        GetPoint(a, start);
        GetPoint(b, end);
        T t = (start + end) * 0.5f;
        GetPoint(mid, t);
        vadd(delta, b, a);
        vscalar(delta, 0.5f);
        vsub(delta, mid);
        if (!(vlen2(delta) < 0.5f) && depth < 10)
        {
            return GetLen2(a, mid, start, t, depth + 1) +
                   GetLen2(mid, b, t, end, depth + 1);
        }
        else
        {
            vsub(b, a);
            return vlen(b);
        }
    }

    T GetLen2(T* a, T* b, T start, T end, int depth)
    {
        T middle[3], delta[3];
        T t = (start + end) * 0.5f;
        GetPoint(middle, t);
        vadd(delta, b, a);
        vscalar(delta, 0.5f);
        vsub(delta, middle);
        if (vlen2(delta) < 0.5f || depth >= 10)
        {
            vsub(delta, b, a);
            return vlen(delta);
        }
        T right = GetLen2(middle, b, t, end, depth + 1);
        return GetLen2(a, middle, start, t, depth + 1) + right;
    }

    T ToSplineTime(T t)
    {
        const int refinements = 6;
        const T tolerance = 0.000001f;
        const T half = 0.5f;
        if (t == 0.0f)
            return t;
        if (t == 1.0f)
            return t;
        T len = GetSplineLen();
        T remaining = len * t;
        T step = t;
        t = 0.0f;
        T distance;
        int i = 0;
        do
        {
            step *= half;
            distance = GetLen(t, t + step);
            if (distance < remaining)
            {
                remaining -= distance;
                t += step;
            }
        } while (++i != refinements);
        if (distance < remaining)
            distance = remaining;
        if (distance < tolerance)
            t += step * half;
        else
            t += step * (remaining / distance);
        return t;
    }

    T GetEvenLen(T start, T end)
    {
        start = ToSplineTime(start);
        end = ToSplineTime(end);
        return GetLen(start, end);
    }

    void GetEvenPoint(T* pos, T t)
    {
        t = ToSplineTime(t);
        GetPoint(pos, t);
    }

    void GetEvenPoint(T* pos, T* velocity, T t)
    {
        t = ToSplineTime(t);
        GetPoint(pos, velocity, t);
    }

private:
    T p0[3], p1[3], p2[3], p3[3];
    T length;
};

#endif
