#include "StrategicCircle.h"
#include <algorithm>
#include <cstdlib>
#include <limits>

namespace Moho {
namespace {
using Point=draw::Point2;
constexpr float epsilon=1.e-5f;
constexpr float largest=std::numeric_limits<float>::max();

// The PC keeps squared radii until the very last store. The working
// circles' default constructor (0xc18810) leaves all three words alone.
struct Disk {
    Point center;
    float squared;
    float Excess(Point p) const {                                            // 0xdad630
        auto d=p-center;
        return float(d.Dot(d))-squared;
    }
};
Disk Pair(Point a,Point b) {                                                 // 0xdad6d0
    const auto d=b-a;
    return {{(a.x+b.x)*.5f,(a.y+b.y)*.5f},float(d.Dot(d)*.25)};
}

Disk Triple(Point a,Point b,Point c) {                                       // 0xdad750
    const auto u=b-a,v=c-a;
    const float det=float(double(u.x)*v.y-double(u.y)*v.x);
    if (std::abs(det)<=epsilon) return {{0,0},largest};
    const float x=float(u.Dot(u)*.5),y=float(v.Dot(v)*.5);
    const float inverse=1.f/det;
    Point d{float((double(v.y)*x-double(u.y)*y)*inverse),
            float((double(u.x)*y-double(v.x)*x)*inverse)};
    return {{a.x+d.x,a.y+d.y},float(d.Dot(d))};
}

// Only one, two or three boundary points can define the current disk.
// When the new point is outside, retain the smallest candidate enclosing
// all the old boundary points. Their order resolves equal-radius ties.
struct Support {
    const Point *a,*b=nullptr,*c=nullptr;
    bool Has(Point p) const {                                                 // 0xdad340
        for (auto* point:{a,b,c}) {
            if (!point) break;
            const auto d=p-*point;
            if (d.Dot(d)<epsilon) return true;
        }
        return false;
    }
    Disk Update(const Point* next) {
        if (!b) {                                                             // 0xdad8b0
            b=next;
            return Pair(*a,*b);
        }
        if (!c) {                                                             // 0xdad910
            auto first=Pair(*a,*next),second=Pair(*b,*next);
            bool fits=first.Excess(*b)<=0;
            if (second.squared<(fits?first.squared:largest) && second.Excess(*a)<=0) {
                a=next;
                return second;
            }
            if (fits) {
                b=next;
                return first;
            }
            c=next;
            return Triple(*a,*b,*c);
        }

        // 0xdada80. For a nearly degenerate set all six tests can miss
        // by a rounding error. Remember the first failed distance of
        // each candidate and pick the smallest miss in that case.
        const Disk choices[]{Pair(*a,*next),Pair(*b,*next),Pair(*c,*next),
                             Triple(*a,*b,*next),Triple(*a,*c,*next),Triple(*b,*c,*next)};
        const Point* checks[][2]{{b,c},{a,c},{a,b},{c,nullptr},{b,nullptr},{a,nullptr}};
        float best=largest,miss=largest;
        int valid=-1,closest=-1;
        for (int i=0;i<6;++i) {
            const auto& disk=choices[i];
            if (!(disk.squared<best)) continue;
            float error=disk.Excess(*checks[i][0]);
            if (error<=0 && checks[i][1]) error=disk.Excess(*checks[i][1]);
            if (error<=0) {
                best=disk.squared;
                valid=i;
            } else if (error<miss) {
                miss=error;
                closest=i;
            }
        }
        int chosen=valid>=0?valid:closest;
        switch (chosen) {
        case 0: b=next;c=nullptr;break;
        case 1: a=next;c=nullptr;break;
        case 2: a=c;b=next;c=nullptr;break;
        case 3: c=next;break;
        case 4: b=next;break;
        case 5: a=next;break;
        default: return {{0,0},largest};
        }
        return choices[chosen];
    }
};
} // namespace

draw::Circle2f StrategicCircle(const std::vector<Point>& points,
                               const std::function<unsigned()>& random) {
    if (points.empty()) return {};
    std::vector<const Point*> order;
    order.reserve(points.size());
    for (auto& p:points) order.push_back(&p);
    for (std::size_t i=order.size()-1;i>0;--i) {
        unsigned value=(random?random():unsigned(std::rand()))&0x7fff;
        std::swap(order[i],order[value%(i+1)]);
    }
    Support boundary{order.front()};
    Disk current{*order.front(),0};
    for (std::size_t i=1;i<order.size();) {
        auto* point=order[i];
        if (!boundary.Has(*point) && current.Excess(*point)>0) {
            auto next=boundary.Update(point);
            if (current.squared<next.squared) {
                current=next;
                i=0;
                continue;
            }
        }
        ++i;
    }
    return {current.center,float(draw::Sqrt(current.squared))};
}
} // namespace Moho
