#pragma once
#include "SimPrecision.h"

namespace Moho::draw {

// The interval searches in Distance2f and Distance3f share the same operations
// (0xda20d0 / 0xda2910 and 0xda23b0 / 0xda2bf0). Temporary samples leave the
// last static closest pair unchanged.
template<class Distance,class Vec>
float MinimumDistance(Distance& query,float& chosenTime,float first,float last,Vec v0,Vec v1,bool squared) {
    auto sample=[&](float t) {
        return squared ? query.GetSquared(t,v0,v1) : query.Get(t,v0,v1);
    };
    auto slope=[&](float t) {
        return squared ? query.GetDerivativeSquared(t,v0,v1) : query.GetDerivative(t,v0,v1);
    };
    auto result=[&](float t,float d) {
        chosenTime=t;
        return d;
    };

    float d=sample(first);
    if (d<=query.ZeroThreshold) return result(first,0);
    float derivative=slope(first);
    if (derivative>=0) return result(first,d);
    const float end=sample(last);
    if (end<=query.ZeroThreshold) return result(last,0);
    if (slope(last)<=0) return result(last,end);

    // Newton iteration to approach first contact. Store each iterate to
    // float after the combined division and subtraction, as on the x87.
    int i=0;
    for (;i<query.MaxIterations;++i) {
        const float next=SimPrecision::Single() ? first-d/derivative : float(first-double(d)/derivative);
        if (next>=last) break;
        const float value=sample(next);
        if (value<=query.ZeroThreshold) return result(next,0);
        const float change=slope(next);
        if (change>=0) break;
        first=next;
        d=value;
        derivative=change;
    }
    if (i==query.MaxIterations) return result(first,d);

    // If the tangent overshoots, bisect the remaining derivative bracket.
    float mid=first;
    for (i=0;i<query.MaxIterations;++i) {
        mid=float((double(first)+last)*.5);
        const float change=slope(mid);
        const float product=change*derivative;
        if (product< -query.ZeroThreshold) last=mid;
        else if (product>query.ZeroThreshold) {
            first=mid;
            derivative=change;
        } else break;
    }
    chosenTime=mid;
    return sample(mid);
}

} // namespace Moho::draw
